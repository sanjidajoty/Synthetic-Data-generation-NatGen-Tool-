static int __rds_rdma_map(struct rds_sock *sp, struct rds_get_mr_args *mng_info,
                          u64 *user_nodemask, struct rds_mr **csum) {
  struct rds_mr *read_property = NULL, *dexdump;
  unsigned int unpack_streams;
  struct page **iter = NULL;
  struct scatterlist *z2;
  void *tv;
  unsigned long arg;
  rds_rdma_cookie_t output;
  unsigned int prefix;
  long ymax;
  int out_size;
  if (0 == sp->rs_bound_addr || !sp->rs_transport) {
    out_size = -ENOTCONN; /* XXX not a great errno */
    goto out;
  }
  if (!sp->rs_transport->get_mr) {
    out_size = -EOPNOTSUPP;
    goto out;
  }
  unpack_streams = rds_pages_in_vec(&mng_info->vec);
  if (0 == unpack_streams) {
    out_size = -EINVAL;
    goto out;
  } /* Restrict the size of mr irrespective of underlying transport
     * To account for unaligned mr regions, subtract one from nr_pages
     */
  if ((RDS_MAX_MSG_SIZE >> PAGE_SHIFT) < (unpack_streams - 1)) {
    out_size = -EMSGSIZE;
    goto out;
  }
  rdsdebug(
      "RDS: get_mr addr %llx len %llu nr_pages %u\n", mng_info->vec.addr,
      mng_info->vec.bytes,
      unpack_streams); /* XXX clamp nr_pages to limit the size of this alloc? */
  iter = kcalloc(unpack_streams, sizeof(struct page *), GFP_KERNEL);
  if (!iter) {
    out_size = -ENOMEM;
    goto out;
  }
  read_property = kzalloc(sizeof(struct rds_mr), GFP_KERNEL);
  if (!read_property) {
    out_size = -ENOMEM;
    goto out;
  }
  refcount_set(&read_property->r_refcount, 1);
  RB_CLEAR_NODE(&read_property->r_rb_node);
  read_property->r_trans = sp->rs_transport;
  read_property->r_sock = sp;
  if (mng_info->arg & RDS_RDMA_USE_ONCE)
    read_property->r_use_once = 1;
  if (mng_info->arg & RDS_RDMA_INVALIDATE)
    read_property->r_invalidate = 1;
  if (mng_info->arg & RDS_RDMA_READWRITE)
    read_property->r_write =
        1; /*
            * Pin the pages that make up the user buffer and transfer the page
            * pointers to the mr's sg array.  We check to see if we've mapped
            * the whole region after transferring the partial page references
            * to the sg array so that we can have one page ref cleanup path.
            *
            * For now we have no flag that tells us whether the mapping is
            * r/o or r/w. We need to assume r/w, or we'll do a lot of RDMA to
            * the zero page.
            */
  out_size = rds_pin_pages(mng_info->vec.addr, unpack_streams, iter, 1);
  if (0 > out_size)
    goto out;
  prefix = out_size;
  z2 = kcalloc(prefix, sizeof(*z2), GFP_KERNEL);
  if (!z2) {
    out_size = -ENOMEM;
    goto out;
  }
  WARN_ON(!prefix);
  sg_init_table(z2, prefix); /* Stick all pages into the scatterlist */
  for (ymax = 0; prefix > ymax; ymax++)
    sg_set_page(&z2[ymax], iter[ymax], PAGE_SIZE, 0);
  rdsdebug("RDS: trans_private nents is %u\n",
           prefix); /* Obtain a transport specific MR. If this succeeds, the
                     * s/g list is now owned by the MR.
                     * Note that dma_map() implies that pending writes are
                     * flushed to RAM, so no dma_sync is needed here. */
  tv = sp->rs_transport->get_mr(z2, prefix, sp, &read_property->r_key);
  if (IS_ERR(tv)) {
    ymax = 0;
    while (prefix > ymax) {
      put_page(sg_page(&z2[ymax]));
      ymax++;
    }
    kfree(z2);
    out_size = PTR_ERR(tv);
    goto out;
  }
  read_property->r_trans_private = tv;
  rdsdebug(
      "RDS: get_mr put_user key is %x cookie_addr %p\n", read_property->r_key,
      (void *)(unsigned long)mng_info
          ->cookie_addr); /* The user may pass us an unaligned address, but we
                           * can only map page aligned regions. So we keep the
                           * offset, and build a 64bit cookie containing <R_Key,
                           * offset> and pass that around. */
  output = rds_rdma_make_cookie(read_property->r_key,
                                mng_info->vec.addr & ~PAGE_MASK);
  if (user_nodemask)
    *user_nodemask = output;
  if (mng_info->cookie_addr &&
      put_user(output, (u64 __user *)(unsigned long)mng_info->cookie_addr)) {
    out_size = -EFAULT;
    goto out;
  } /* Inserting the new MR into the rbtree bumps its
     * reference count. */
  spin_lock_irqsave(&sp->rs_rdma_lock, arg);
  dexdump =
      rds_mr_tree_walk(&sp->rs_rdma_keys, read_property->r_key, read_property);
  spin_unlock_irqrestore(&sp->rs_rdma_lock, arg);
  BUG_ON(dexdump && read_property != dexdump);
  rdsdebug("RDS: get_mr key is %x\n", read_property->r_key);
  if (csum) {
    refcount_inc(&read_property->r_refcount);
    *csum = read_property;
  }
  out_size = 0;
out:
  kfree(iter);
  if (read_property)
    rds_mr_put(read_property);
  return out_size;
}