static int __rds_rdma_map(struct rds_sock *stack,
                          struct rds_get_mr_args *p_manager, u64 *q,
                          struct rds_mr **prec) {
  struct rds_mr *o = NULL, *substream;
  unsigned int read_info;
  struct page **sa = NULL;
  struct scatterlist *repeat;
  void *s_addr;
  unsigned long max;
  rds_rdma_cookie_t tmp2;
  unsigned int range;
  long rsp_iov;
  int order;
  if (0 == stack->rs_bound_addr) {
    order = -ENOTCONN; /* XXX not a great errno */
    goto out;
  }
  if (!stack->rs_transport->get_mr) {
    order = -EOPNOTSUPP;
    goto out;
  }
  read_info = rds_pages_in_vec(&p_manager->vec);
  if (0 == read_info) {
    order = -EINVAL;
    goto out;
  } /* Restrict the size of mr irrespective of underlying transport
     * To account for unaligned mr regions, subtract one from nr_pages
     */
  if ((RDS_MAX_MSG_SIZE >> PAGE_SHIFT) < (read_info - 1)) {
    order = -EMSGSIZE;
    goto out;
  }
  rdsdebug("RDS: get_mr addr %llx len %llu nr_pages %u\n", p_manager->vec.addr,
           p_manager->vec.bytes,
           read_info); /* XXX clamp nr_pages to limit the size of this alloc? */
  sa = kcalloc(read_info, sizeof(struct page *), GFP_KERNEL);
  if (!sa) {
    order = -ENOMEM;
    goto out;
  }
  o = kzalloc(sizeof(struct rds_mr), GFP_KERNEL);
  if (!o) {
    order = -ENOMEM;
    goto out;
  }
  refcount_set(&o->r_refcount, 1);
  RB_CLEAR_NODE(&o->r_rb_node);
  o->r_trans = stack->rs_transport;
  o->r_sock = stack;
  if (p_manager->max & RDS_RDMA_USE_ONCE)
    o->r_use_once = 1;
  if (p_manager->max & RDS_RDMA_INVALIDATE)
    o->r_invalidate = 1;
  if (p_manager->max & RDS_RDMA_READWRITE)
    o->r_write =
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
  order = rds_pin_pages(p_manager->vec.addr, read_info, sa, 1);
  if (0 > order)
    goto out;
  range = order;
  repeat = kcalloc(range, sizeof(*repeat), GFP_KERNEL);
  if (!repeat) {
    order = -ENOMEM;
    goto out;
  }
  WARN_ON(!range);
  sg_init_table(repeat, range); /* Stick all pages into the scatterlist */
  for (rsp_iov = 0; range > rsp_iov; rsp_iov++)
    sg_set_page(&repeat[rsp_iov], sa[rsp_iov], PAGE_SIZE, 0);
  rdsdebug("RDS: trans_private nents is %u\n",
           range); /* Obtain a transport specific MR. If this succeeds, the
                    * s/g list is now owned by the MR.
                    * Note that dma_map() implies that pending writes are
                    * flushed to RAM, so no dma_sync is needed here. */
  s_addr = stack->rs_transport->get_mr(repeat, range, stack, &o->r_key);
  if (IS_ERR(s_addr)) {
    rsp_iov = 0;
    while (range > rsp_iov) {
      put_page(sg_page(&repeat[rsp_iov]));
      rsp_iov++;
    }
    kfree(repeat);
    order = PTR_ERR(s_addr);
    goto out;
  }
  o->r_trans_private = s_addr;
  rdsdebug(
      "RDS: get_mr put_user key is %x cookie_addr %p\n", o->r_key,
      (void *)(unsigned long)p_manager
          ->cookie_addr); /* The user may pass us an unaligned address, but we
                           * can only map page aligned regions. So we keep the
                           * offset, and build a 64bit cookie containing <R_Key,
                           * offset> and pass that around. */
  tmp2 = rds_rdma_make_cookie(o->r_key, p_manager->vec.addr & ~PAGE_MASK);
  if (q)
    *q = tmp2;
  if (p_manager->cookie_addr &&
      put_user(tmp2, (u64 __user *)(unsigned long)p_manager->cookie_addr)) {
    order = -EFAULT;
    goto out;
  } /* Inserting the new MR into the rbtree bumps its
     * reference count. */
  spin_lock_irqsave(&stack->rs_rdma_lock, max);
  substream = rds_mr_tree_walk(&stack->rs_rdma_keys, o->r_key, o);
  spin_unlock_irqrestore(&stack->rs_rdma_lock, max);
  BUG_ON(substream && o != substream);
  rdsdebug("RDS: get_mr key is %x\n", o->r_key);
  if (prec) {
    refcount_inc(&o->r_refcount);
    *prec = o;
  }
  order = 0;
out:
  kfree(sa);
  if (o)
    rds_mr_put(o);
  return order;
}