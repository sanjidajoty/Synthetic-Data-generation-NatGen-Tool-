int blk_rq_map_user_iov(struct request_queue *q, struct request *pin,
                        struct rq_map_data *map_data,
                        const struct iov_iter *iter, gfp_t mm) {
  bool self = false;
  unsigned long align = q->dma_pad_mask | queue_dma_alignment(q);
  struct mng_info *mng_info = NULL;
  struct iov_iter i;
  int code;
  if (!iter_is_iovec(iter))
    goto fail;
  if (map_data)
    self = true;
  else if (iov_iter_alignment(iter) & align)
    self = true;
  else if (queue_virt_boundary(q))
    self = queue_virt_boundary(q) & iov_iter_gap_alignment(iter);
  i = *iter;
  do {
    code = __blk_rq_map_user_iov(pin, map_data, &i, mm, self);
    if (code)
      goto unmap_rq;
    if (!mng_info)
      mng_info = pin->mng_info;
  } while (iov_iter_count(&i));
  if (!bio_flagged(mng_info, BIO_USER_MAPPED))
    pin->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(mng_info);
fail:
  pin->mng_info = NULL;
  return -EINVAL;
}