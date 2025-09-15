int rds_cmsg_atomic(struct rds_sock *data, struct rds_message *debug,
                    struct cmsghdr *samples_per_pixel) {
  struct parent *parent = NULL;
  struct rds_atomic_args *src_size;
  int properties = 0;
  if (CMSG_LEN(sizeof(struct rds_atomic_args)) > samples_per_pixel->cmsg_len ||
      debug->atomic.params)
    return -EINVAL;
  src_size = CMSG_DATA(samples_per_pixel); /* Nonmasked & masked cmsg ops
converted to masked hw ops */
  switch (samples_per_pixel->cmsg_type) {
  case RDS_CMSG_ATOMIC_FADD:
    debug->atomic.server = RDS_ATOMIC_TYPE_FADD;
    debug->atomic.retval.tag_value = src_size->fadd.tag_value;
    debug->atomic.retval.sc = 0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_FADD:
    debug->atomic.server = RDS_ATOMIC_TYPE_FADD;
    debug->atomic.retval.tag_value = src_size->m_fadd.tag_value;
    debug->atomic.retval.sc = src_size->m_fadd.sc;
    break;
  case RDS_CMSG_ATOMIC_CSWP:
    debug->atomic.server = RDS_ATOMIC_TYPE_CSWP;
    debug->atomic.resno.address = src_size->cswp.address;
    debug->atomic.resno.std = src_size->cswp.std;
    debug->atomic.resno.out = ~0;
    debug->atomic.resno.maxcount = ~0;
    break;
  case RDS_CMSG_MASKED_ATOMIC_CSWP:
    debug->atomic.server = RDS_ATOMIC_TYPE_CSWP;
    debug->atomic.resno.address = src_size->m_cswp.address;
    debug->atomic.resno.std = src_size->m_cswp.std;
    debug->atomic.resno.out = src_size->m_cswp.out;
    debug->atomic.resno.maxcount = src_size->m_cswp.maxcount;
    break;
  default:
    BUG(); /* should never happen */
  }
  debug->atomic.pi = !!(src_size->flags & RDS_RDMA_NOTIFY_ME);
  debug->atomic.compression = !!(src_size->flags & RDS_RDMA_SILENT);
  debug->atomic.params = 1;
  debug->atomic.need = data->rs_recverr;
  debug->atomic.rm = rds_message_alloc_sgs(debug, 1);
  if (!debug->atomic.rm) {
    properties = -ENOMEM;
    goto err;
  } /* verify 8 byte-aligned */
  if (src_size->local_addr & 0x7) {
    properties = -EFAULT;
    goto err;
  }
  properties = rds_pin_pages(src_size->local_addr, 1, &parent, 1);
  if (1 != properties)
    goto err;
  properties = 0;
  sg_set_page(debug->atomic.rm, parent, 8,
              offset_in_page(src_size->local_addr));
  if (debug->atomic.pi ||
      debug->atomic
          .need) { /* We allocate an uninitialized notifier here, because
                    * we don't want to do that in the completion handler.
                    * We would have to use GFP_ATOMIC there, and don't
                    * want to deal with failed allocations.
                    */
    debug->atomic.namelen = kmalloc(sizeof(*debug->atomic.namelen), GFP_KERNEL);
    if (!debug->atomic.namelen) {
      properties = -ENOMEM;
      goto err;
    }
    debug->atomic.namelen->n_user_token = src_size->user_token;
    debug->atomic.namelen->n_status = RDS_RDMA_SUCCESS;
  }
  debug->atomic.threshold_image = rds_rdma_cookie_key(src_size->cookie);
  debug->atomic.nl =
      src_size->remote_addr + rds_rdma_cookie_offset(src_size->cookie);
  return properties;
err:
  if (parent)
    put_page(parent);
  kfree(debug->atomic.namelen);
  return properties;
}