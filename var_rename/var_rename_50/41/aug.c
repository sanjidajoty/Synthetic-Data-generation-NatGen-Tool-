int blk_init_allocated_queue(struct request_queue *v) {
  WARN_ON_ONCE(v->mq_ops);
  v->fq = blk_alloc_flush_queue(v, NUMA_NO_NODE, v->cmd_size);
  if (!v->fq)
    return -ENOMEM;
  if (v->init_rq_fn && v->init_rq_fn(v, v->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&v->root_rl, v, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&v->timeout_work, blk_timeout_work);
  v->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(v, blk_queue_bio);
  v->sg_reserved_size = INT_MAX;
  if (elevator_init(v))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (v->exit_rq_fn)
    v->exit_rq_fn(v, v->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(v->fq);
  return -ENOMEM;
}