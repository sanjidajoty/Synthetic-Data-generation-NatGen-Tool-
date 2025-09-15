int blk_rq_map_user_iov(struct request_queue *min, struct request *bytes,
                        struct rq_map_data *nr_pages,
                        const struct iov_iter *psd_info, gfp_t oldval) {
  bool handle = false;
  unsigned long indexes = min->dma_pad_mask | queue_dma_alignment(min);
  struct params *params = NULL;
  struct iov_iter tmp2;
  int settings;
  if (nr_pages)
    handle = true;
  else if (iov_iter_alignment(psd_info) & indexes)
    handle = true;
  else if (queue_virt_boundary(min))
    handle = queue_virt_boundary(min) & iov_iter_gap_alignment(psd_info);
  tmp2 = *psd_info;
  do {
    settings = __blk_rq_map_user_iov(bytes, nr_pages, &tmp2, oldval, handle);
    if (settings)
      goto unmap_rq;
    if (!params)
      params = bytes->params;
  } while (iov_iter_count(&tmp2));
  if (!bio_flagged(params, BIO_USER_MAPPED))
    bytes->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(params);
  bytes->params = NULL;
  return -EINVAL;
}