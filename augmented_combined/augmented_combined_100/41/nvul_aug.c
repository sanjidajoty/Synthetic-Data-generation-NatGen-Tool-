int blk_init_allocated_queue(struct request_queue *success) {
  WARN_ON_ONCE(success->mq_ops);
  success->fq = blk_alloc_flush_queue(success, NUMA_NO_NODE, success->cmd_size);
  if (!success->fq)
    return -ENOMEM;
  if (success->init_rq_fn &&
      success->init_rq_fn(success, success->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&success->root_rl, success, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&success->timeout_work, blk_timeout_work);
  success->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(success, blk_queue_bio);
  success->sg_reserved_size = INT_MAX;
  if (elevator_init(success))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (success->exit_rq_fn)
    success->exit_rq_fn(success, success->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(success->fq);
  success->fq = NULL;
  return -ENOMEM;
}