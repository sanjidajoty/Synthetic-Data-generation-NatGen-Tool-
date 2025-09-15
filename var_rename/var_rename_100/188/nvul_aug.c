int rds_cmsg_atomic(struct rds_sock *den, struct rds_message *magick,
                    struct cmsghdr *clone_info) {
  struct top *top = NULL;
  struct rds_atomic_args *str_type;
  int ch = 0;
  if (clone_info->cmsg_len < CMSG_LEN(sizeof(struct rds_atomic_args)) ||
      magick->atomic.offs)
    return -EINVAL;
  str_type = CMSG_DATA(
      clone_info); /* Nonmasked & masked cmsg ops converted to masked hw ops */
  switch (clone_info->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    magick->atomic.vector = RDS_ATOMIC_TYPE_FADD;
    magick->atomic.proc.string = str_type->fadd.string;
    magick->atomic.proc.bits = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    magick->atomic.vector = RDS_ATOMIC_TYPE_FADD;
    magick->atomic.proc.string = str_type->m_fadd.string;
    magick->atomic.proc.bits = str_type->m_fadd.bits;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    magick->atomic.vector = RDS_ATOMIC_TYPE_CSWP;
    magick->atomic.user_data.buff = str_type->cswp.buff;
    magick->atomic.user_data.sin_port = str_type->cswp.sin_port;
    magick->atomic.user_data.height = ~0;
    magick->atomic.user_data.w = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    magick->atomic.vector = RDS_ATOMIC_TYPE_CSWP;
    magick->atomic.user_data.buff = str_type->m_cswp.buff;
    magick->atomic.user_data.sin_port = str_type->m_cswp.sin_port;
    magick->atomic.user_data.height = str_type->m_cswp.height;
    magick->atomic.user_data.w = str_type->m_cswp.w;
    break;
  default:
    BUG(); /* should never happen */
  }
  magick->atomic.size = !!(str_type->flags & RDS_RDMA_NOTIFY_ME);
  magick->atomic.sk = !!(str_type->flags & RDS_RDMA_SILENT);
  magick->atomic.offs = 1;
  magick->atomic.channels = den->rs_recverr;
  magick->atomic.marker = rds_message_alloc_sgs(magick, 1);
  if (!magick->atomic.marker) {
    ch = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (str_type->local_addr & 0x7) {
    ch = -EFAULT;
    goto err;
  }
  ch = rds_pin_pages(str_type->local_addr, 1, &top, 1);
  if (ch != 1)
    goto err;
  ch = 0;
  sg_set_page(magick->atomic.marker, top, 8,
              offset_in_page(str_type->local_addr));
  if (magick->atomic.size ||
      magick->atomic
          .channels) { /* We allocate an uninitialized notifier here, because
                        * we don't want to do that in the completion handler. We
                        * would have to use GFP_ATOMIC there, and don't want to
                        * deal with failed allocations.
                        */
    magick->atomic.min_offset =
        kmalloc(sizeof(*magick->atomic.min_offset), GFP_KERNEL);
    if (!magick->atomic.min_offset) {
      ch = -ENOMEM;
      goto err;
    }
    magick->atomic.min_offset->n_user_token = str_type->user_token;
    magick->atomic.min_offset->n_status = RDS_RDMA_SUCCESS;
  }
  magick->atomic.bus = rds_rdma_cookie_key(str_type->cookie);
  magick->atomic.prev =
      str_type->remote_addr + rds_rdma_cookie_offset(str_type->cookie);
  return ch;
err:
  if (top)
    put_page(top);
  magick->atomic.offs = 0;
  kfree(magick->atomic.min_offset);
  return ch;
}