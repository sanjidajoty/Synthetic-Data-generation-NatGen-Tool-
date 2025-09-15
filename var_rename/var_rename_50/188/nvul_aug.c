int rds_cmsg_atomic(struct rds_sock *image_view, struct rds_message *string,
                    struct cmsghdr *f) {
  struct separate *separate = NULL;
  struct rds_atomic_args *args;
  int ret = 0;
  if (f->cmsg_len < CMSG_LEN(sizeof(struct rds_atomic_args)) ||
      string->atomic.buffer)
    return -EINVAL;
  args =
      CMSG_DATA(f); /* Nonmasked & masked cmsg ops converted to masked hw ops */
  switch (f->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    string->atomic.link_section_name = RDS_ATOMIC_TYPE_FADD;
    string->atomic.op_m_fadd.add = args->fadd.add;
    string->atomic.op_m_fadd.threshold_view = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    string->atomic.link_section_name = RDS_ATOMIC_TYPE_FADD;
    string->atomic.op_m_fadd.add = args->m_fadd.add;
    string->atomic.op_m_fadd.threshold_view = args->m_fadd.threshold_view;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    string->atomic.link_section_name = RDS_ATOMIC_TYPE_CSWP;
    string->atomic.options.compare = args->cswp.compare;
    string->atomic.options.zip = args->cswp.zip;
    string->atomic.options.compare_mask = ~0;
    string->atomic.options.data_size = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    string->atomic.link_section_name = RDS_ATOMIC_TYPE_CSWP;
    string->atomic.options.compare = args->m_cswp.compare;
    string->atomic.options.zip = args->m_cswp.zip;
    string->atomic.options.compare_mask = args->m_cswp.compare_mask;
    string->atomic.options.data_size = args->m_cswp.data_size;
    break;
  default:
    BUG(); /* should never happen */
  }
  string->atomic.op_notify = !!(args->flags & RDS_RDMA_NOTIFY_ME);
  string->atomic.sdb = !!(args->flags & RDS_RDMA_SILENT);
  string->atomic.buffer = 1;
  string->atomic.op_recverr = image_view->rs_recverr;
  string->atomic.op_sg = rds_message_alloc_sgs(string, 1);
  if (!string->atomic.op_sg) {
    ret = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (args->local_addr & 0x7) {
    ret = -EFAULT;
    goto err;
  }
  ret = rds_pin_pages(args->local_addr, 1, &separate, 1);
  if (ret != 1)
    goto err;
  ret = 0;
  sg_set_page(string->atomic.op_sg, separate, 8,
              offset_in_page(args->local_addr));
  if (string->atomic.op_notify ||
      string->atomic
          .op_recverr) { /* We allocate an uninitialized notifier here, because
                          * we don't want to do that in the completion handler.
                          * We would have to use GFP_ATOMIC there, and don't
                          * want to deal with failed allocations.
                          */
    string->atomic.op_notifier =
        kmalloc(sizeof(*string->atomic.op_notifier), GFP_KERNEL);
    if (!string->atomic.op_notifier) {
      ret = -ENOMEM;
      goto err;
    }
    string->atomic.op_notifier->n_user_token = args->user_token;
    string->atomic.op_notifier->n_status = RDS_RDMA_SUCCESS;
  }
  string->atomic.op_rkey = rds_rdma_cookie_key(args->cookie);
  string->atomic.sock =
      args->remote_addr + rds_rdma_cookie_offset(args->cookie);
  return ret;
err:
  if (separate)
    put_page(separate);
  string->atomic.buffer = 0;
  kfree(string->atomic.op_notifier);
  return ret;
}