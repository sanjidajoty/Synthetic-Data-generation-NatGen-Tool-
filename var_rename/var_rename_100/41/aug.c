int blk_init_allocated_queue(struct request_queue *st) {
  WARN_ON_ONCE(st->mq_ops);
  st->fq = blk_alloc_flush_queue(st, NUMA_NO_NODE, st->cmd_size);
  if (!st->fq)
    return -ENOMEM;
  if (st->init_rq_fn && st->init_rq_fn(st, st->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&st->root_rl, st, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&st->timeout_work, blk_timeout_work);
  st->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(st, blk_queue_bio);
  st->sg_reserved_size = INT_MAX;
  if (elevator_init(st))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (st->exit_rq_fn)
    st->exit_rq_fn(st, st->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(st->fq);
  return -ENOMEM;
}