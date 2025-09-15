int rds_cmsg_atomic(struct rds_sock *res, struct rds_message *rm,
                    struct cmsghdr *nc) {
  struct page *page = NULL;
  struct rds_atomic_args *args;
  int ret = 0;
  if (nc->cmsg_len < CMSG_LEN(sizeof(struct rds_atomic_args)) ||
      rm->atomic.parent)
    return -EINVAL;
  args = CMSG_DATA(
      nc); /* Nonmasked & masked cmsg ops converted to masked hw ops */
  switch (nc->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    rm->atomic.maxval = RDS_ATOMIC_TYPE_FADD;
    rm->atomic.module.ok = args->fadd.ok;
    rm->atomic.module.nocarry_mask = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    rm->atomic.maxval = RDS_ATOMIC_TYPE_FADD;
    rm->atomic.module.ok = args->m_fadd.ok;
    rm->atomic.module.nocarry_mask = args->m_fadd.nocarry_mask;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    rm->atomic.maxval = RDS_ATOMIC_TYPE_CSWP;
    rm->atomic.op_m_cswp.method = args->cswp.method;
    rm->atomic.op_m_cswp.swap = args->cswp.swap;
    rm->atomic.op_m_cswp.rpx = ~0;
    rm->atomic.op_m_cswp.swap_mask = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    rm->atomic.maxval = RDS_ATOMIC_TYPE_CSWP;
    rm->atomic.op_m_cswp.method = args->m_cswp.method;
    rm->atomic.op_m_cswp.swap = args->m_cswp.swap;
    rm->atomic.op_m_cswp.rpx = args->m_cswp.rpx;
    rm->atomic.op_m_cswp.swap_mask = args->m_cswp.swap_mask;
    break;
  default:
    BUG(); /* should never happen */
  }
  rm->atomic.prclyrno = !!(args->flags & RDS_RDMA_NOTIFY_ME);
  rm->atomic.op_silent = !!(args->flags & RDS_RDMA_SILENT);
  rm->atomic.parent = 1;
  rm->atomic.nbytes = res->rs_recverr;
  rm->atomic.op_sg = rds_message_alloc_sgs(rm, 1);
  if (!rm->atomic.op_sg) {
    ret = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (args->local_addr & 0x7) {
    ret = -EFAULT;
    goto err;
  }
  ret = rds_pin_pages(args->local_addr, 1, &page, 1);
  if (ret != 1)
    goto err;
  ret = 0;
  sg_set_page(rm->atomic.op_sg, page, 8, offset_in_page(args->local_addr));
  if (rm->atomic.prclyrno ||
      rm->atomic.nbytes) { /* We allocate an uninitialized notifier here,
                            * because we don't want to do that in the completion
                            * handler. We would have to use GFP_ATOMIC there,
                            * and don't want to deal with failed allocations.
                            */
    rm->atomic.buffer = kmalloc(sizeof(*rm->atomic.buffer), GFP_KERNEL);
    if (!rm->atomic.buffer) {
      ret = -ENOMEM;
      goto err;
    }
    rm->atomic.buffer->n_user_token = args->user_token;
    rm->atomic.buffer->n_status = RDS_RDMA_SUCCESS;
  }
  rm->atomic.y0 = rds_rdma_cookie_key(args->cookie);
  rm->atomic.op_remote_addr =
      args->remote_addr + rds_rdma_cookie_offset(args->cookie);
  return ret;
err:
  if (page)
    put_page(page);
  kfree(rm->atomic.buffer);
  return ret;
}