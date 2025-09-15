int rds_cmsg_atomic(struct rds_sock *s_len, struct rds_message *min_offset,
                    struct cmsghdr *cmsg) {
  struct page *page = NULL;
  struct rds_atomic_args *avpkt;
  int ret = 0;
  if (cmsg->cmsg_len < CMSG_LEN(sizeof(struct rds_atomic_args)) ||
      min_offset->atomic.marker)
    return -EINVAL;
  avpkt = CMSG_DATA(
      cmsg); /* Nonmasked & masked cmsg ops converted to masked hw ops */
  switch (cmsg->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    min_offset->atomic.rlvlno = RDS_ATOMIC_TYPE_FADD;
    min_offset->atomic.op_m_fadd.temp = avpkt->fadd.temp;
    min_offset->atomic.op_m_fadd.nocarry_mask = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    min_offset->atomic.rlvlno = RDS_ATOMIC_TYPE_FADD;
    min_offset->atomic.op_m_fadd.temp = avpkt->m_fadd.temp;
    min_offset->atomic.op_m_fadd.nocarry_mask = avpkt->m_fadd.nocarry_mask;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    min_offset->atomic.rlvlno = RDS_ATOMIC_TYPE_CSWP;
    min_offset->atomic.read_info.value = avpkt->cswp.value;
    min_offset->atomic.read_info.columns = avpkt->cswp.columns;
    min_offset->atomic.read_info.compare_mask = ~0;
    min_offset->atomic.read_info.swap_mask = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    min_offset->atomic.rlvlno = RDS_ATOMIC_TYPE_CSWP;
    min_offset->atomic.read_info.value = avpkt->m_cswp.value;
    min_offset->atomic.read_info.columns = avpkt->m_cswp.columns;
    min_offset->atomic.read_info.compare_mask = avpkt->m_cswp.compare_mask;
    min_offset->atomic.read_info.swap_mask = avpkt->m_cswp.swap_mask;
    break;
  default:
    BUG(); /* should never happen */
  }
  min_offset->atomic.nibble = !!(avpkt->flags & RDS_RDMA_NOTIFY_ME);
  min_offset->atomic.gamma = !!(avpkt->flags & RDS_RDMA_SILENT);
  min_offset->atomic.marker = 1;
  min_offset->atomic.op_recverr = s_len->rs_recverr;
  min_offset->atomic.op_sg = rds_message_alloc_sgs(min_offset, 1);
  if (!min_offset->atomic.op_sg) {
    ret = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (avpkt->local_addr & 0x7) {
    ret = -EFAULT;
    goto err;
  }
  ret = rds_pin_pages(avpkt->local_addr, 1, &page, 1);
  if (1 != ret)
    goto err;
  ret = 0;
  sg_set_page(min_offset->atomic.op_sg, page, 8,
              offset_in_page(avpkt->local_addr));
  if (min_offset->atomic.nibble ||
      min_offset->atomic
          .op_recverr) { /* We allocate an uninitialized notifier here, because
                          * we don't want to do that in the completion handler.
                          * We would have to use GFP_ATOMIC there, and don't
                          * want to deal with failed allocations.
                          */
    min_offset->atomic.op_notifier =
        kmalloc(sizeof(*min_offset->atomic.op_notifier), GFP_KERNEL);
    if (!min_offset->atomic.op_notifier) {
      ret = -ENOMEM;
      goto err;
    }
    min_offset->atomic.op_notifier->n_user_token = avpkt->user_token;
    min_offset->atomic.op_notifier->n_status = RDS_RDMA_SUCCESS;
  }
  min_offset->atomic.sdb = rds_rdma_cookie_key(avpkt->cookie);
  min_offset->atomic.op_remote_addr =
      avpkt->remote_addr + rds_rdma_cookie_offset(avpkt->cookie);
  return ret;
err:
  if (page)
    put_page(page);
  kfree(min_offset->atomic.op_notifier);
  return ret;
}