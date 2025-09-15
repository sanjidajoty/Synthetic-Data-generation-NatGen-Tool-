int blk_init_allocated_queue(struct request_queue *iov) {
  WARN_ON_ONCE(iov->mq_ops);
  iov->fq = blk_alloc_flush_queue(iov, NUMA_NO_NODE, iov->cmd_size);
  if (!iov->fq)
    return -ENOMEM;
  if (iov->init_rq_fn && iov->init_rq_fn(iov, iov->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&iov->root_rl, iov, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&iov->timeout_work, blk_timeout_work);
  iov->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(iov, blk_queue_bio);
  iov->sg_reserved_size = INT_MAX;
  if (elevator_init(iov))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (iov->exit_rq_fn)
    iov->exit_rq_fn(iov, iov->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(iov->fq);
  iov->fq = NULL;
  return -ENOMEM;
}