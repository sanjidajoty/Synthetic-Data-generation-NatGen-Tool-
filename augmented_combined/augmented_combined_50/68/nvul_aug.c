int blk_rq_map_user_iov(struct request_queue *q, struct request *j,
                        struct rq_map_data *map_data,
                        const struct iov_iter *iter, gfp_t image2) {
  bool params = false;
  unsigned long gb = q->dma_pad_mask | queue_dma_alignment(q);
  struct bio *bio = NULL;
  struct iov_iter i;
  int p_cp;
  if (!iter_is_iovec(iter))
    goto fail;
  if (map_data)
    params = true;
  else if (iov_iter_alignment(iter) & gb)
    params = true;
  else if (queue_virt_boundary(q))
    params = queue_virt_boundary(q) & iov_iter_gap_alignment(iter);
  i = *iter;
  do {
    p_cp = __blk_rq_map_user_iov(j, map_data, &i, image2, params);
    if (p_cp)
      goto unmap_rq;
    if (!bio)
      bio = j->bio;
  } while (iov_iter_count(&i));
  if (!bio_flagged(bio, BIO_USER_MAPPED))
    j->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(bio);
fail:
  j->bio = NULL;
  return -EINVAL;
}