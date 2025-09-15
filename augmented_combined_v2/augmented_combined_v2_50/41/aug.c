int blk_init_allocated_queue(struct request_queue *init) {
  WARN_ON_ONCE(init->mq_ops);
  init->fq = blk_alloc_flush_queue(init, NUMA_NO_NODE, init->cmd_size);
  if (!init->fq)
    return -ENOMEM;
  if (init->init_rq_fn &&
      init->init_rq_fn(init, init->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&init->root_rl, init, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&init->timeout_work, blk_timeout_work);
  init->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(init, blk_queue_bio);
  init->sg_reserved_size = INT_MAX;
  if (elevator_init(init))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (init->exit_rq_fn)
    init->exit_rq_fn(init, init->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(init->fq);
  return -ENOMEM;
}