int ring_buffer_resize(struct ring_buffer *o, unsigned long cp, int ctx) {
  struct ring_buffer_per_cpu *unknown3;
  unsigned long config;
  int quantum, data_size = 0;
  if (!o)
    return cp;
  if (RING_BUFFER_ALL_CPUS != ctx && !cpumask_test_cpu(ctx, o->cpumask))
    return cp;
  cp = DIV_ROUND_UP(cp, BUF_PAGE_SIZE);
  cp *= BUF_PAGE_SIZE;
  if (BUF_PAGE_SIZE * 2 > cp)
    cp = BUF_PAGE_SIZE * 2;
  config = DIV_ROUND_UP(cp, BUF_PAGE_SIZE);
  if (atomic_read(&o->resize_disabled))
    return -EBUSY;
  mutex_lock(&o->mutex);
  if (RING_BUFFER_ALL_CPUS != ctx) {
    if (!cpumask_test_cpu(ctx, o->cpumask))
      goto out;
    unknown3 = o->buffers[ctx];
    if (unknown3->config == config)
      goto out;
    unknown3->nr_pages_to_update = config - unknown3->config;
    INIT_LIST_HEAD(&unknown3->new_pages);
    if (0 < unknown3->nr_pages_to_update &&
        __rb_allocate_pages(unknown3->nr_pages_to_update, &unknown3->new_pages,
                            ctx)) {
      data_size = -ENOMEM;
      goto out_err;
    }
    get_online_cpus();
    if (!cpu_online(ctx))
      rb_update_pages(unknown3);
    else {
      schedule_work_on(ctx, &unknown3->update_pages_work);
      wait_for_completion(&unknown3->update_done);
    }
    unknown3->nr_pages_to_update = 0;
    put_online_cpus();
  } else {
    for_each_buffer_cpu(o, quantum) {
      unknown3 = o->buffers[quantum];
      unknown3->nr_pages_to_update = config - unknown3->config;
      if (0 >= unknown3->nr_pages_to_update)
        continue;
      INIT_LIST_HEAD(&unknown3->new_pages);
      if (__rb_allocate_pages(unknown3->nr_pages_to_update,
                              &unknown3->new_pages, quantum)) {
        data_size = -ENOMEM;
        goto out_err;
      }
    }
    get_online_cpus();
    for_each_buffer_cpu(o, quantum) {
      unknown3 = o->buffers[quantum];
      if (!unknown3->nr_pages_to_update)
        continue;
      if (!cpu_online(quantum)) {
        rb_update_pages(unknown3);
        unknown3->nr_pages_to_update = 0;
      } else {
        schedule_work_on(quantum, &unknown3->update_pages_work);
      }
    }
    for_each_buffer_cpu(o, quantum) {
      unknown3 = o->buffers[quantum];
      if (!unknown3->nr_pages_to_update)
        continue;
      if (cpu_online(quantum))
        wait_for_completion(&unknown3->update_done);
      unknown3->nr_pages_to_update = 0;
    }
    put_online_cpus();
  }
out:
  if (atomic_read(&o->record_disabled)) {
    atomic_inc(&o->record_disabled);
    synchronize_sched();
    for_each_buffer_cpu(o, quantum) {
      unknown3 = o->buffers[quantum];
      rb_check_pages(unknown3);
    }
    atomic_dec(&o->record_disabled);
  }
  mutex_unlock(&o->mutex);
  return cp;
out_err:
  for_each_buffer_cpu(o, quantum) {
    struct buffer_page *rc, *rsp_iov;
    unknown3 = o->buffers[quantum];
    unknown3->nr_pages_to_update = 0;
    if (list_empty(&unknown3->new_pages))
      continue;
    list_for_each_entry_safe(rc, rsp_iov, &unknown3->new_pages, list) {
      list_del_init(&rc->list);
      free_buffer_page(rc);
    }
  }
  mutex_unlock(&o->mutex);
  return data_size;
}