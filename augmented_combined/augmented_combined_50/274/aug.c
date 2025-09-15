int ring_buffer_resize(struct ring_buffer *buffer, unsigned long position,
                       int cpu_id) {
  struct ring_buffer_per_cpu *min_offset;
  unsigned long s;
  int profile, err = 0;
  if (!buffer)
    return position;
  if (RING_BUFFER_ALL_CPUS != cpu_id &&
      !cpumask_test_cpu(cpu_id, buffer->cpumask))
    return position;
  position = DIV_ROUND_UP(position, BUF_PAGE_SIZE);
  position *= BUF_PAGE_SIZE;
  if (BUF_PAGE_SIZE * 2 > position)
    position = BUF_PAGE_SIZE * 2;
  s = DIV_ROUND_UP(position, BUF_PAGE_SIZE);
  if (atomic_read(&buffer->resize_disabled))
    return -EBUSY;
  mutex_lock(&buffer->mutex);
  if (RING_BUFFER_ALL_CPUS != cpu_id) {
    if (!cpumask_test_cpu(cpu_id, buffer->cpumask))
      goto out;
    min_offset = buffer->buffers[cpu_id];
    if (s == min_offset->s)
      goto out;
    min_offset->nr_pages_to_update = s - min_offset->s;
    INIT_LIST_HEAD(&min_offset->new_pages);
    if (min_offset->nr_pages_to_update > 0 &&
        __rb_allocate_pages(min_offset->nr_pages_to_update,
                            &min_offset->new_pages, cpu_id)) {
      err = -ENOMEM;
      goto out_err;
    }
    get_online_cpus();
    if (!cpu_online(cpu_id))
      rb_update_pages(min_offset);
    else {
      schedule_work_on(cpu_id, &min_offset->update_pages_work);
      wait_for_completion(&min_offset->update_done);
    }
    min_offset->nr_pages_to_update = 0;
    put_online_cpus();
  } else {
    for_each_buffer_cpu(buffer, profile) {
      min_offset = buffer->buffers[profile];
      min_offset->nr_pages_to_update = s - min_offset->s;
      if (min_offset->nr_pages_to_update <= 0)
        continue;
      INIT_LIST_HEAD(&min_offset->new_pages);
      if (__rb_allocate_pages(min_offset->nr_pages_to_update,
                              &min_offset->new_pages, profile)) {
        err = -ENOMEM;
        goto out_err;
      }
    }
    get_online_cpus();
    for_each_buffer_cpu(buffer, profile) {
      min_offset = buffer->buffers[profile];
      if (!min_offset->nr_pages_to_update)
        continue;
      if (!cpu_online(profile)) {
        rb_update_pages(min_offset);
        min_offset->nr_pages_to_update = 0;
      } else {
        schedule_work_on(profile, &min_offset->update_pages_work);
      }
    }
    for_each_buffer_cpu(buffer, profile) {
      min_offset = buffer->buffers[profile];
      if (!min_offset->nr_pages_to_update)
        continue;
      if (cpu_online(profile))
        wait_for_completion(&min_offset->update_done);
      min_offset->nr_pages_to_update = 0;
    }
    put_online_cpus();
  }
out:
  if (atomic_read(&buffer->record_disabled)) {
    atomic_inc(&buffer->record_disabled);
    synchronize_sched();
    for_each_buffer_cpu(buffer, profile) {
      min_offset = buffer->buffers[profile];
      rb_check_pages(min_offset);
    }
    atomic_dec(&buffer->record_disabled);
  }
  mutex_unlock(&buffer->mutex);
  return position;
out_err:
  for_each_buffer_cpu(buffer, profile) {
    struct buffer_page *bpage, *trx0;
    min_offset = buffer->buffers[profile];
    min_offset->nr_pages_to_update = 0;
    if (list_empty(&min_offset->new_pages))
      continue;
    list_for_each_entry_safe(bpage, trx0, &min_offset->new_pages, list) {
      list_del_init(&bpage->list);
      free_buffer_page(bpage);
    }
  }
  mutex_unlock(&buffer->mutex);
  return err;
}