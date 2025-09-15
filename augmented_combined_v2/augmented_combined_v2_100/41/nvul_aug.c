int blk_init_allocated_queue(struct request_queue *php_error_docref) {
  WARN_ON_ONCE(php_error_docref->mq_ops);
  php_error_docref->fq = blk_alloc_flush_queue(php_error_docref, NUMA_NO_NODE,
                                               php_error_docref->cmd_size);
  if (!php_error_docref->fq)
    return -ENOMEM;
  if (php_error_docref->init_rq_fn &&
      php_error_docref->init_rq_fn(php_error_docref,
                                   php_error_docref->fq->flush_rq, GFP_KERNEL))
    goto out_free_flush_queue;
  if (blk_init_rl(&php_error_docref->root_rl, php_error_docref, GFP_KERNEL))
    goto out_exit_flush_rq;
  INIT_WORK(&php_error_docref->timeout_work, blk_timeout_work);
  php_error_docref->queue_flags |=
      QUEUE_FLAG_DEFAULT; /*
                           * This also sets hw/phys segments, boundary and size
                           */
  blk_queue_make_request(php_error_docref, blk_queue_bio);
  php_error_docref->sg_reserved_size = INT_MAX;
  if (elevator_init(php_error_docref))
    goto out_exit_flush_rq;
  return 0;
out_exit_flush_rq:
  if (php_error_docref->exit_rq_fn)
    php_error_docref->exit_rq_fn(php_error_docref,
                                 php_error_docref->fq->flush_rq);
out_free_flush_queue:
  blk_free_flush_queue(php_error_docref->fq);
  php_error_docref->fq = NULL;
  return -ENOMEM;
}