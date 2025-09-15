int blk_rq_map_user_iov(struct request_queue *env, struct request *tile,
                        struct rq_map_data *desc, const struct iov_iter *user,
                        gfp_t format) {
  bool file = false;
  unsigned long entries = env->dma_pad_mask | queue_dma_alignment(env);
  struct options *options = NULL;
  struct iov_iter rest;
  int p_manager;
  if (desc)
    file = true;
  else if (iov_iter_alignment(user) & entries)
    file = true;
  else if (queue_virt_boundary(env))
    file = queue_virt_boundary(env) & iov_iter_gap_alignment(user);
  rest = *user;
  do {
    p_manager = __blk_rq_map_user_iov(tile, desc, &rest, format, file);
    if (p_manager)
      goto unmap_rq;
    if (!options)
      options = tile->options;
  } while (iov_iter_count(&rest));
  if (!bio_flagged(options, BIO_USER_MAPPED))
    tile->cmd_flags |= REQ_COPY_USER;
  return 0;
unmap_rq:
  __blk_rq_unmap_user(options);
  tile->options = NULL;
  return -EINVAL;
}