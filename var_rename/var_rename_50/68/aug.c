int blk_rq_map_user_iov(struct request_queue *palette, struct request *rq,
                        struct rq_map_data *map_data,
                        const struct iov_iter *insn, gfp_t gfp_mask) {
  bool tmp = false;
  unsigned long tiff = palette->dma_pad_mask | queue_dma_alignment(palette);
  struct bio *bio = NULL;
  struct iov_iter i;
  int intf;
  if (map_data)
    tmp = true;
  else if (iov_iter_alignment(insn) & tiff)
    tmp = true;
  else if (queue_virt_boundary(palette))
    tmp = queue_virt_boundary(palette) & iov_iter_gap_alignment(insn);
  i = *insn;
  do {
    intf = __blk_rq_map_user_iov(rq, map_data, &i, gfp_mask, tmp);
    if (intf)
      goto unmap_rq;
    if (!bio)
      bio = rq->bio;
  } while (iov_iter_count(&i));
  if (!bio_flagged(bio, BIO_USER_MAPPED))
    rq->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(bio);
  rq->bio = NULL;
  return -EINVAL;
}