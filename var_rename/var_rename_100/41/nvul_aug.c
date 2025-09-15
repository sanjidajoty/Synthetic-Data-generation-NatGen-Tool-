int blk_init_allocated_queue(struct request_queue *ref) {
  WARN_ON_ONCE(ref->mq_ops);
  ref->fq = blk_alloc_flush_queue(ref, NUMA_NO_NODE, ref->cmd_size);
  if (!ref->fq)
    return -ENOMEM;
  if (ref->init_rq_fn && ref->init_rq_fn(ref, ref->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&ref->root_rl, ref, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&ref->timeout_work, blk_timeout_work);
  ref->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(ref, blk_queue_bio);
  ref->sg_reserved_size = INT_MAX;
  if (elevator_init(ref))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (ref->exit_rq_fn)
    ref->exit_rq_fn(ref, ref->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(ref->fq);
  ref->fq = NULL;
  return -ENOMEM;
}