static int __rds_rdma_map(struct rds_sock *sequence,
                          struct rds_get_mr_args *ssl, u64 *name_len,
                          struct rds_mr **user_data) {
  struct rds_mr *mm = NULL, *mem;
  unsigned int stats;
  struct page **key = NULL;
  struct scatterlist *y1;
  void *delta;
  unsigned long passwd;
  rds_rdma_cookie_t entry;
  unsigned int length;
  long rpy;
  int old;
  if (sequence->rs_bound_addr == 0 || !sequence->rs_transport) {
    old = -ENOTCONN; /* XXX not a great errno */
    goto out;
  }
  if (!sequence->rs_transport->get_mr) {
    old = -EOPNOTSUPP;
    goto out;
  }
  stats = rds_pages_in_vec(&ssl->vec);
  if (stats == 0) {
    old = -EINVAL;
    goto out;
  } /* Restrict the size of mr irrespective of underlying transport
     * To account for unaligned mr regions, subtract one from nr_pages
     */
  if ((stats - 1) > (RDS_MAX_MSG_SIZE >> PAGE_SHIFT)) {
    old = -EMSGSIZE;
    goto out;
  }
  rdsdebug("RDS: get_mr addr %llx len %llu nr_pages %u\n", ssl->vec.addr,
           ssl->vec.bytes,
           stats); /* XXX clamp nr_pages to limit the size of this alloc? */
  key = kcalloc(stats, sizeof(struct page *), GFP_KERNEL);
  if (!key) {
    old = -ENOMEM;
    goto out;
  }
  mm = kzalloc(sizeof(struct rds_mr), GFP_KERNEL);
  if (!mm) {
    old = -ENOMEM;
    goto out;
  }
  refcount_set(&mm->r_refcount, 1);
  RB_CLEAR_NODE(&mm->r_rb_node);
  mm->r_trans = sequence->rs_transport;
  mm->r_sock = sequence;
  if (ssl->passwd & RDS_RDMA_USE_ONCE)
    mm->r_use_once = 1;
  if (ssl->passwd & RDS_RDMA_INVALIDATE)
    mm->r_invalidate = 1;
  if (ssl->passwd & RDS_RDMA_READWRITE)
    mm->r_write =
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
  old = rds_pin_pages(ssl->vec.addr, stats, key, 1);
  if (old < 0)
    goto out;
  length = old;
  y1 = kcalloc(length, sizeof(*y1), GFP_KERNEL);
  if (!y1) {
    old = -ENOMEM;
    goto out;
  }
  WARN_ON(!length);
  sg_init_table(y1, length); /* Stick all pages into the scatterlist */
  for (rpy = 0; rpy < length; rpy++)
    sg_set_page(&y1[rpy], key[rpy], PAGE_SIZE, 0);
  rdsdebug("RDS: trans_private nents is %u\n",
           length); /* Obtain a transport specific MR. If this succeeds, the
                     * s/g list is now owned by the MR.
                     * Note that dma_map() implies that pending writes are
                     * flushed to RAM, so no dma_sync is needed here. */
  delta = sequence->rs_transport->get_mr(y1, length, sequence, &mm->r_key);
  if (IS_ERR(delta)) {
    for (rpy = 0; rpy < length; rpy++)
      put_page(sg_page(&y1[rpy]));
    kfree(y1);
    old = PTR_ERR(delta);
    goto out;
  }
  mm->r_trans_private = delta;
  rdsdebug(
      "RDS: get_mr put_user key is %x cookie_addr %p\n", mm->r_key,
      (void *)(unsigned long)
          ssl->cookie_addr); /* The user may pass us an unaligned address, but
                              * we can only map page aligned regions. So we keep
                              * the offset, and build a 64bit cookie containing
                              * <R_Key, offset> and pass that around. */
  entry = rds_rdma_make_cookie(mm->r_key, ssl->vec.addr & ~PAGE_MASK);
  if (name_len)
    *name_len = entry;
  if (ssl->cookie_addr &&
      put_user(entry, (u64 __user *)(unsigned long)ssl->cookie_addr)) {
    old = -EFAULT;
    goto out;
  } /* Inserting the new MR into the rbtree bumps its
     * reference count. */
  spin_lock_irqsave(&sequence->rs_rdma_lock, passwd);
  mem = rds_mr_tree_walk(&sequence->rs_rdma_keys, mm->r_key, mm);
  spin_unlock_irqrestore(&sequence->rs_rdma_lock, passwd);
  BUG_ON(mem && mem != mm);
  rdsdebug("RDS: get_mr key is %x\n", mm->r_key);
  if (user_data) {
    refcount_inc(&mm->r_refcount);
    *user_data = mm;
  }
  old = 0;
out:
  kfree(key);
  if (mm)
    rds_mr_put(mm);
  return old;
}