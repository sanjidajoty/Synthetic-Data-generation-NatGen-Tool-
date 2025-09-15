static int __rds_rdma_map(struct rds_sock *temp, struct rds_get_mr_args *desc,
                          u64 *parameters, struct rds_mr **mr_ret) {
  struct rds_mr *green_primary = NULL, *found;
  unsigned int position;
  struct page **pages = NULL;
  struct scatterlist *sg;
  void *net;
  unsigned long timestamp;
  rds_rdma_cookie_t x;
  unsigned int nents;
  long i;
  int ret;
  if (temp->rs_bound_addr == 0 || !temp->rs_transport) {
    ret = -ENOTCONN; /* XXX not a great errno */
    goto out;
  }
  if (!temp->rs_transport->get_mr) {
    ret = -EOPNOTSUPP;
    goto out;
  }
  position = rds_pages_in_vec(&desc->vec);
  if (position == 0) {
    ret = -EINVAL;
    goto out;
  } /* Restrict the size of mr irrespective of underlying transport
     * To account for unaligned mr regions, subtract one from nr_pages
     */
  if ((position - 1) > (RDS_MAX_MSG_SIZE >> PAGE_SHIFT)) {
    ret = -EMSGSIZE;
    goto out;
  }
  rdsdebug("RDS: get_mr addr %llx len %llu nr_pages %u\n", desc->vec.addr,
           desc->vec.bytes,
           position); /* XXX clamp nr_pages to limit the size of this alloc? */
  pages = kcalloc(position, sizeof(struct page *), GFP_KERNEL);
  if (!pages) {
    ret = -ENOMEM;
    goto out;
  }
  green_primary = kzalloc(sizeof(struct rds_mr), GFP_KERNEL);
  if (!green_primary) {
    ret = -ENOMEM;
    goto out;
  }
  refcount_set(&green_primary->r_refcount, 1);
  RB_CLEAR_NODE(&green_primary->r_rb_node);
  green_primary->r_trans = temp->rs_transport;
  green_primary->r_sock = temp;
  if (desc->timestamp & RDS_RDMA_USE_ONCE)
    green_primary->r_use_once = 1;
  if (desc->timestamp & RDS_RDMA_INVALIDATE)
    green_primary->r_invalidate = 1;
  if (desc->timestamp & RDS_RDMA_READWRITE)
    green_primary->r_write =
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
  ret = rds_pin_pages(desc->vec.addr, position, pages, 1);
  if (ret < 0)
    goto out;
  nents = ret;
  sg = kcalloc(nents, sizeof(*sg), GFP_KERNEL);
  if (!sg) {
    ret = -ENOMEM;
    goto out;
  }
  WARN_ON(!nents);
  sg_init_table(sg, nents); /* Stick all pages into the scatterlist */
  for (i = 0; i < nents; i++)
    sg_set_page(&sg[i], pages[i], PAGE_SIZE, 0);
  rdsdebug("RDS: trans_private nents is %u\n",
           nents); /* Obtain a transport specific MR. If this succeeds, the
                    * s/g list is now owned by the MR.
                    * Note that dma_map() implies that pending writes are
                    * flushed to RAM, so no dma_sync is needed here. */
  net = temp->rs_transport->get_mr(sg, nents, temp, &green_primary->r_key);
  if (IS_ERR(net)) {
    for (i = 0; i < nents; i++)
      put_page(sg_page(&sg[i]));
    kfree(sg);
    ret = PTR_ERR(net);
    goto out;
  }
  green_primary->r_trans_private = net;
  rdsdebug(
      "RDS: get_mr put_user key is %x cookie_addr %p\n", green_primary->r_key,
      (void *)(unsigned long)desc
          ->cookie_addr); /* The user may pass us an unaligned address, but we
                           * can only map page aligned regions. So we keep the
                           * offset, and build a 64bit cookie containing <R_Key,
                           * offset> and pass that around. */
  x = rds_rdma_make_cookie(green_primary->r_key, desc->vec.addr & ~PAGE_MASK);
  if (parameters)
    *parameters = x;
  if (desc->cookie_addr &&
      put_user(x, (u64 __user *)(unsigned long)desc->cookie_addr)) {
    ret = -EFAULT;
    goto out;
  } /* Inserting the new MR into the rbtree bumps its
     * reference count. */
  spin_lock_irqsave(&temp->rs_rdma_lock, timestamp);
  found = rds_mr_tree_walk(&temp->rs_rdma_keys, green_primary->r_key,
                           green_primary);
  spin_unlock_irqrestore(&temp->rs_rdma_lock, timestamp);
  BUG_ON(found && found != green_primary);
  rdsdebug("RDS: get_mr key is %x\n", green_primary->r_key);
  if (mr_ret) {
    refcount_inc(&green_primary->r_refcount);
    *mr_ret = green_primary;
  }
  ret = 0;
out:
  kfree(pages);
  if (green_primary)
    rds_mr_put(green_primary);
  return ret;
}