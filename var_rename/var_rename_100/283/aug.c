static int __rds_rdma_map(struct rds_sock *magick_restrict,
                          struct rds_get_mr_args *reg, u64 *res,
                          struct rds_mr **vma) {
  struct rds_mr *timestamp = NULL, *retval;
  unsigned int info;
  struct page **z2 = NULL;
  struct scatterlist *methods;
  void *photometric;
  unsigned long progress;
  rds_rdma_cookie_t rs;
  unsigned int val;
  long param;
  int tmp;
  if (magick_restrict->rs_bound_addr == 0) {
    tmp = -ENOTCONN; /* XXX not a great errno */
    goto out;
  }
  if (!magick_restrict->rs_transport->get_mr) {
    tmp = -EOPNOTSUPP;
    goto out;
  }
  info = rds_pages_in_vec(&reg->vec);
  if (info == 0) {
    tmp = -EINVAL;
    goto out;
  } /* Restrict the size of mr irrespective of underlying transport
     * To account for unaligned mr regions, subtract one from nr_pages
     */
  if ((info - 1) > (RDS_MAX_MSG_SIZE >> PAGE_SHIFT)) {
    tmp = -EMSGSIZE;
    goto out;
  }
  rdsdebug("RDS: get_mr addr %llx len %llu nr_pages %u\n", reg->vec.addr,
           reg->vec.bytes,
           info); /* XXX clamp nr_pages to limit the size of this alloc? */
  z2 = kcalloc(info, sizeof(struct page *), GFP_KERNEL);
  if (!z2) {
    tmp = -ENOMEM;
    goto out;
  }
  timestamp = kzalloc(sizeof(struct rds_mr), GFP_KERNEL);
  if (!timestamp) {
    tmp = -ENOMEM;
    goto out;
  }
  refcount_set(&timestamp->r_refcount, 1);
  RB_CLEAR_NODE(&timestamp->r_rb_node);
  timestamp->r_trans = magick_restrict->rs_transport;
  timestamp->r_sock = magick_restrict;
  if (reg->progress & RDS_RDMA_USE_ONCE)
    timestamp->r_use_once = 1;
  if (reg->progress & RDS_RDMA_INVALIDATE)
    timestamp->r_invalidate = 1;
  if (reg->progress & RDS_RDMA_READWRITE)
    timestamp->r_write =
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
  tmp = rds_pin_pages(reg->vec.addr, info, z2, 1);
  if (tmp < 0)
    goto out;
  val = tmp;
  methods = kcalloc(val, sizeof(*methods), GFP_KERNEL);
  if (!methods) {
    tmp = -ENOMEM;
    goto out;
  }
  WARN_ON(!val);
  sg_init_table(methods, val); /* Stick all pages into the scatterlist */
  for (param = 0; param < val; param++)
    sg_set_page(&methods[param], z2[param], PAGE_SIZE, 0);
  rdsdebug("RDS: trans_private nents is %u\n",
           val); /* Obtain a transport specific MR. If this succeeds, the
                  * s/g list is now owned by the MR.
                  * Note that dma_map() implies that pending writes are
                  * flushed to RAM, so no dma_sync is needed here. */
  photometric = magick_restrict->rs_transport->get_mr(
      methods, val, magick_restrict, &timestamp->r_key);
  if (IS_ERR(photometric)) {
    for (param = 0; param < val; param++)
      put_page(sg_page(&methods[param]));
    kfree(methods);
    tmp = PTR_ERR(photometric);
    goto out;
  }
  timestamp->r_trans_private = photometric;
  rdsdebug(
      "RDS: get_mr put_user key is %x cookie_addr %p\n", timestamp->r_key,
      (void *)(unsigned long)
          reg->cookie_addr); /* The user may pass us an unaligned address, but
                              * we can only map page aligned regions. So we keep
                              * the offset, and build a 64bit cookie containing
                              * <R_Key, offset> and pass that around. */
  rs = rds_rdma_make_cookie(timestamp->r_key, reg->vec.addr & ~PAGE_MASK);
  if (res)
    *res = rs;
  if (reg->cookie_addr &&
      put_user(rs, (u64 __user *)(unsigned long)reg->cookie_addr)) {
    tmp = -EFAULT;
    goto out;
  } /* Inserting the new MR into the rbtree bumps its
     * reference count. */
  spin_lock_irqsave(&magick_restrict->rs_rdma_lock, progress);
  retval = rds_mr_tree_walk(&magick_restrict->rs_rdma_keys, timestamp->r_key,
                            timestamp);
  spin_unlock_irqrestore(&magick_restrict->rs_rdma_lock, progress);
  BUG_ON(retval && retval != timestamp);
  rdsdebug("RDS: get_mr key is %x\n", timestamp->r_key);
  if (vma) {
    refcount_inc(&timestamp->r_refcount);
    *vma = timestamp;
  }
  tmp = 0;
out:
  kfree(z2);
  if (timestamp)
    rds_mr_put(timestamp);
  return tmp;
}