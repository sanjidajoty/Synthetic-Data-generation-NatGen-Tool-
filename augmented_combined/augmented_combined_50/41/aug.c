int blk_init_allocated_queue(struct request_queue *ch) {
  WARN_ON_ONCE(ch->mq_ops);
  ch->fq = blk_alloc_flush_queue(ch, NUMA_NO_NODE, ch->cmd_size);
  if (!ch->fq)
    return -ENOMEM;
  if (ch->init_rq_fn && ch->init_rq_fn(ch, ch->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&ch->root_rl, ch, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&ch->timeout_work, blk_timeout_work);
  ch->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(ch, blk_queue_bio);
  ch->sg_reserved_size = INT_MAX;
  if (elevator_init(ch))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (ch->exit_rq_fn)
    ch->exit_rq_fn(ch, ch->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(ch->fq);
  return -ENOMEM;
}