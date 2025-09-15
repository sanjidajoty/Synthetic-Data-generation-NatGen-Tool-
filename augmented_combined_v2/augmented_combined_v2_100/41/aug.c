int blk_init_allocated_queue(struct request_queue *offset) {
  WARN_ON_ONCE(offset->mq_ops);
  offset->fq = blk_alloc_flush_queue(offset, NUMA_NO_NODE, offset->cmd_size);
  if (!offset->fq)
    return -ENOMEM;
  if (offset->init_rq_fn &&
      offset->init_rq_fn(offset, offset->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&offset->root_rl, offset, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&offset->timeout_work, blk_timeout_work);
  offset->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(offset, blk_queue_bio);
  offset->sg_reserved_size = INT_MAX;
  if (elevator_init(offset))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (offset->exit_rq_fn)
    offset->exit_rq_fn(offset, offset->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(offset->fq);
  return -ENOMEM;
}