int blk_rq_map_user_iov(struct request_queue *op, struct request *stride,
                        struct rq_map_data *resp_buftype,
                        const struct iov_iter *retval, gfp_t filename) {
  bool arg = false;
  unsigned long threshold_image = op->dma_pad_mask | queue_dma_alignment(op);
  struct proceed *proceed = NULL;
  struct iov_iter magic;
  int proto;
  if (!iter_is_iovec(retval))
    goto fail;
  if (resp_buftype)
    arg = true;
  else if (iov_iter_alignment(retval) & threshold_image)
    arg = true;
  else if (queue_virt_boundary(op))
    arg = queue_virt_boundary(op) & iov_iter_gap_alignment(retval);
  magic = *retval;
  do {
    proto = __blk_rq_map_user_iov(stride, resp_buftype, &magic, filename, arg);
    if (proto)
      goto unmap_rq;
    if (!proceed)
      proceed = stride->proceed;
  } while (iov_iter_count(&magic));
  if (!bio_flagged(proceed, BIO_USER_MAPPED))
    stride->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(proceed);
fail:
  stride->proceed = NULL;
  return -EINVAL;
}