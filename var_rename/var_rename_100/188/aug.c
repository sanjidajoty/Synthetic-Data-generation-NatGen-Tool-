int rds_cmsg_atomic(struct rds_sock *page, struct rds_message *pdev,
                    struct cmsghdr *flush) {
  struct sg *sg = NULL;
  struct rds_atomic_args *r;
  int avpkt = 0;
  if (flush->cmsg_len < CMSG_LEN(sizeof(struct rds_atomic_args)) ||
      pdev->atomic.byte)
    return -EINVAL;
  r = CMSG_DATA(
      flush); /* Nonmasked & masked cmsg ops converted to masked hw ops */
  switch (flush->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    pdev->atomic.parent = RDS_ATOMIC_TYPE_FADD;
    pdev->atomic.quantum.file = r->fadd.file;
    pdev->atomic.quantum.height = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    pdev->atomic.parent = RDS_ATOMIC_TYPE_FADD;
    pdev->atomic.quantum.file = r->m_fadd.file;
    pdev->atomic.quantum.height = r->m_fadd.height;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    pdev->atomic.parent = RDS_ATOMIC_TYPE_CSWP;
    pdev->atomic.sgnd.vstart = r->cswp.vstart;
    pdev->atomic.sgnd.ii = r->cswp.ii;
    pdev->atomic.sgnd.samples_per_pixel = ~0;
    pdev->atomic.sgnd.type = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    pdev->atomic.parent = RDS_ATOMIC_TYPE_CSWP;
    pdev->atomic.sgnd.vstart = r->m_cswp.vstart;
    pdev->atomic.sgnd.ii = r->m_cswp.ii;
    pdev->atomic.sgnd.samples_per_pixel = r->m_cswp.samples_per_pixel;
    pdev->atomic.sgnd.type = r->m_cswp.type;
    break;
  default:
    BUG(); /* should never happen */
  }
  pdev->atomic.needle = !!(r->flags & RDS_RDMA_NOTIFY_ME);
  pdev->atomic.rlvlno = !!(r->flags & RDS_RDMA_SILENT);
  pdev->atomic.byte = 1;
  pdev->atomic.attr = page->rs_recverr;
  pdev->atomic.logging = rds_message_alloc_sgs(pdev, 1);
  if (!pdev->atomic.logging) {
    avpkt = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (r->local_addr & 0x7) {
    avpkt = -EFAULT;
    goto err;
  }
  avpkt = rds_pin_pages(r->local_addr, 1, &sg, 1);
  if (avpkt != 1)
    goto err;
  avpkt = 0;
  sg_set_page(pdev->atomic.logging, sg, 8, offset_in_page(r->local_addr));
  if (pdev->atomic.needle ||
      pdev->atomic.attr) { /* We allocate an uninitialized notifier here,
                            * because we don't want to do that in the completion
                            * handler. We would have to use GFP_ATOMIC there,
                            * and don't want to deal with failed allocations.
                            */
    pdev->atomic.success = kmalloc(sizeof(*pdev->atomic.success), GFP_KERNEL);
    if (!pdev->atomic.success) {
      avpkt = -ENOMEM;
      goto err;
    }
    pdev->atomic.success->n_user_token = r->user_token;
    pdev->atomic.success->n_status = RDS_RDMA_SUCCESS;
  }
  pdev->atomic.bits = rds_rdma_cookie_key(r->cookie);
  pdev->atomic.ses = r->remote_addr + rds_rdma_cookie_offset(r->cookie);
  return avpkt;
err:
  if (sg)
    put_page(sg);
  kfree(pdev->atomic.success);
  return avpkt;
}