int blk_init_allocated_queue(struct request_queue *parameters) {
  WARN_ON_ONCE(parameters->mq_ops);
  parameters->fq =
      blk_alloc_flush_queue(parameters, NUMA_NO_NODE, parameters->cmd_size);
  if (!parameters->fq)
    return -ENOMEM;
  if (parameters->init_rq_fn &&
      parameters->init_rq_fn(parameters, parameters->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&parameters->root_rl, parameters, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&parameters->timeout_work, blk_timeout_work);
  parameters->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(parameters, blk_queue_bio);
  parameters->sg_reserved_size = INT_MAX;
  if (elevator_init(parameters))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (parameters->exit_rq_fn)
    parameters->exit_rq_fn(parameters, parameters->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(parameters->fq);
  return -ENOMEM;
}