int blk_init_allocated_queue(struct request_queue *k) {
  WARN_ON_ONCE(k->mq_ops);
  k->fq = blk_alloc_flush_queue(k, NUMA_NO_NODE, k->cmd_size);
  if (!k->fq)
    return -ENOMEM;
  if (k->init_rq_fn && k->init_rq_fn(k, k->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&k->root_rl, k, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&k->timeout_work, blk_timeout_work);
  k->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(k, blk_queue_bio);
  k->sg_reserved_size = INT_MAX;
  if (elevator_init(k))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (k->exit_rq_fn)
    k->exit_rq_fn(k, k->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(k->fq);
  k->fq = NULL;
  return -ENOMEM;
}