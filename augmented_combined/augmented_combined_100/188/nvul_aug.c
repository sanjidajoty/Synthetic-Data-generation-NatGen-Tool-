int rds_cmsg_atomic(struct rds_sock *p_cp, struct rds_message *input,
                    struct cmsghdr *resp) {
  struct status *status = NULL;
  struct rds_atomic_args *marker;
  int out = 0;
  if (CMSG_LEN(sizeof(struct rds_atomic_args)) > resp->cmsg_len ||
      input->atomic.b)
    return -EINVAL;
  marker = CMSG_DATA(
      resp); /* Nonmasked & masked cmsg ops converted to masked hw ops */
  switch (resp->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    input->atomic.buf_len = RDS_ATOMIC_TYPE_FADD;
    input->atomic.cp.sgnd = marker->fadd.sgnd;
    input->atomic.cp.uc = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    input->atomic.buf_len = RDS_ATOMIC_TYPE_FADD;
    input->atomic.cp.sgnd = marker->m_fadd.sgnd;
    input->atomic.cp.uc = marker->m_fadd.uc;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    input->atomic.buf_len = RDS_ATOMIC_TYPE_CSWP;
    input->atomic.base.test = marker->cswp.test;
    input->atomic.base.rv = marker->cswp.rv;
    input->atomic.base.from = ~0;
    input->atomic.base.cnt = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    input->atomic.buf_len = RDS_ATOMIC_TYPE_CSWP;
    input->atomic.base.test = marker->m_cswp.test;
    input->atomic.base.rv = marker->m_cswp.rv;
    input->atomic.base.from = marker->m_cswp.from;
    input->atomic.base.cnt = marker->m_cswp.cnt;
    break;
  default:
    BUG(); /* should never happen */
  }
  input->atomic.dexdump = !!(marker->flags & RDS_RDMA_NOTIFY_ME);
  input->atomic.user_nodemask = !!(marker->flags & RDS_RDMA_SILENT);
  input->atomic.b = 1;
  input->atomic.uid = p_cp->rs_recverr;
  input->atomic.arg = rds_message_alloc_sgs(input, 1);
  if (!input->atomic.arg) {
    out = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (marker->local_addr & 0x7) {
    out = -EFAULT;
    goto err;
  }
  out = rds_pin_pages(marker->local_addr, 1, &status, 1);
  if (1 != out)
    goto err;
  out = 0;
  sg_set_page(input->atomic.arg, status, 8, offset_in_page(marker->local_addr));
  if (input->atomic.dexdump ||
      input->atomic.uid) { /* We allocate an uninitialized notifier here,
                            * because we don't want to do that in the completion
                            * handler. We would have to use GFP_ATOMIC there,
                            * and don't want to deal with failed allocations.
                            */
    input->atomic.avail_in =
        kmalloc(sizeof(*input->atomic.avail_in), GFP_KERNEL);
    if (!input->atomic.avail_in) {
      out = -ENOMEM;
      goto err;
    }
    input->atomic.avail_in->n_user_token = marker->user_token;
    input->atomic.avail_in->n_status = RDS_RDMA_SUCCESS;
  }
  input->atomic.iov_base = rds_rdma_cookie_key(marker->cookie);
  input->atomic.nbytes =
      marker->remote_addr + rds_rdma_cookie_offset(marker->cookie);
  return out;
err:
  if (status)
    put_page(status);
  input->atomic.b = 0;
  kfree(input->atomic.avail_in);
  return out;
}