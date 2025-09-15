int blk_init_allocated_queue(struct request_queue *i32) {
  WARN_ON_ONCE(i32->mq_ops);
  i32->fq = blk_alloc_flush_queue(i32, NUMA_NO_NODE, i32->cmd_size);
  if (!i32->fq)
    return -ENOMEM;
  if (i32->init_rq_fn && i32->init_rq_fn(i32, i32->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&i32->root_rl, i32, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&i32->timeout_work, blk_timeout_work);
  i32->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(i32, blk_queue_bio);
  i32->sg_reserved_size = INT_MAX;
  if (elevator_init(i32))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (i32->exit_rq_fn)
    i32->exit_rq_fn(i32, i32->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(i32->fq);
  i32->fq = NULL;
  return -ENOMEM;
}