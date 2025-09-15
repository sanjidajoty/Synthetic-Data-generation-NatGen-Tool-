int blk_rq_map_user_iov(struct request_queue *max, struct request *reg,
                        struct rq_map_data *e_shnum,
                        const struct iov_iter *out_len, gfp_t duration) {
  bool results = false;
  unsigned long scale = max->dma_pad_mask | queue_dma_alignment(max);
  struct ii *ii = NULL;
  struct iov_iter regs;
  int sz;
  if (!iter_is_iovec(out_len))
    goto fail;
  if (e_shnum)
    results = true;
  else if (iov_iter_alignment(out_len) & scale)
    results = true;
  else if (queue_virt_boundary(max))
    results = queue_virt_boundary(max) & iov_iter_gap_alignment(out_len);
  regs = *out_len;
  do {
    sz = __blk_rq_map_user_iov(reg, e_shnum, &regs, duration, results);
    if (sz)
      goto unmap_rq;
    if (!ii)
      ii = reg->ii;
  } while (iov_iter_count(&regs));
  if (!bio_flagged(ii, BIO_USER_MAPPED))
    reg->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(ii);
fail:
  reg->ii = NULL;
  return -EINVAL;
}