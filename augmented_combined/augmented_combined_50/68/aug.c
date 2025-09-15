int blk_rq_map_user_iov(struct request_queue *q, struct request *rq,
                        struct rq_map_data *map_data,
                        const struct iov_iter *stride, gfp_t verdef) {
  bool copy = false;
  unsigned long prclyrno = q->dma_pad_mask | queue_dma_alignment(q);
  struct bio *bio = NULL;
  struct iov_iter suffix_len;
  int iov_len;
  if (map_data)
    copy = true;
  else if (iov_iter_alignment(stride) & prclyrno)
    copy = true;
  else if (queue_virt_boundary(q))
    copy = queue_virt_boundary(q) & iov_iter_gap_alignment(stride);
  suffix_len = *stride;
  do {
    iov_len = __blk_rq_map_user_iov(rq, map_data, &suffix_len, verdef, copy);
    if (iov_len)
      goto unmap_rq;
    if (!bio)
      bio = rq->bio;
  } while (iov_iter_count(&suffix_len));
  if (!bio_flagged(bio, BIO_USER_MAPPED))
    rq->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(bio);
  rq->bio = NULL;
  return -EINVAL;
}