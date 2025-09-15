int rds_cmsg_atomic(struct rds_sock *offsets, struct rds_message *rm,
                    struct cmsghdr *cmsg) {
  struct proc *proc = NULL;
  struct rds_atomic_args *argc;
  int notification = 0;
  if (cmsg->cmsg_len < CMSG_LEN(sizeof(struct rds_atomic_args)) ||
      rm->atomic.op_active)
    return -EINVAL;
  argc = CMSG_DATA(
      cmsg); /* Nonmasked & masked cmsg ops converted to masked hw ops */
  switch (cmsg->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    rm->atomic.alpha = RDS_ATOMIC_TYPE_FADD;
    rm->atomic.op_m_fadd.add = argc->fadd.add;
    rm->atomic.op_m_fadd.order = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    rm->atomic.alpha = RDS_ATOMIC_TYPE_FADD;
    rm->atomic.op_m_fadd.add = argc->m_fadd.add;
    rm->atomic.op_m_fadd.order = argc->m_fadd.order;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    rm->atomic.alpha = RDS_ATOMIC_TYPE_CSWP;
    rm->atomic.op_m_cswp.compare = argc->cswp.compare;
    rm->atomic.op_m_cswp.fs = argc->cswp.fs;
    rm->atomic.op_m_cswp.compare_mask = ~0;
    rm->atomic.op_m_cswp.swap_mask = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    rm->atomic.alpha = RDS_ATOMIC_TYPE_CSWP;
    rm->atomic.op_m_cswp.compare = argc->m_cswp.compare;
    rm->atomic.op_m_cswp.fs = argc->m_cswp.fs;
    rm->atomic.op_m_cswp.compare_mask = argc->m_cswp.compare_mask;
    rm->atomic.op_m_cswp.swap_mask = argc->m_cswp.swap_mask;
    break;
  default:
    BUG(); /* should never happen */
  }
  rm->atomic.m = !!(argc->flags & RDS_RDMA_NOTIFY_ME);
  rm->atomic.sym_count = !!(argc->flags & RDS_RDMA_SILENT);
  rm->atomic.op_active = 1;
  rm->atomic.sdb = offsets->rs_recverr;
  rm->atomic.reg = rds_message_alloc_sgs(rm, 1);
  if (!rm->atomic.reg) {
    notification = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (argc->local_addr & 0x7) {
    notification = -EFAULT;
    goto err;
  }
  notification = rds_pin_pages(argc->local_addr, 1, &proc, 1);
  if (1 != notification)
    goto err;
  notification = 0;
  sg_set_page(rm->atomic.reg, proc, 8, offset_in_page(argc->local_addr));
  if (rm->atomic.m ||
      rm->atomic.sdb) { /* We allocate an uninitialized notifier here, because
                         * we don't want to do that in the completion handler.
                         * We would have to use GFP_ATOMIC there, and don't
                         * want to deal with failed allocations.
                         */
    rm->atomic.op_notifier =
        kmalloc(sizeof(*rm->atomic.op_notifier), GFP_KERNEL);
    if (!rm->atomic.op_notifier) {
      notification = -ENOMEM;
      goto err;
    }
    rm->atomic.op_notifier->n_user_token = argc->user_token;
    rm->atomic.op_notifier->n_status = RDS_RDMA_SUCCESS;
  }
  rm->atomic.rqst = rds_rdma_cookie_key(argc->cookie);
  rm->atomic.op_remote_addr =
      argc->remote_addr + rds_rdma_cookie_offset(argc->cookie);
  return notification;
err:
  if (proc)
    put_page(proc);
  rm->atomic.op_active = 0;
  kfree(rm->atomic.op_notifier);
  return notification;
}