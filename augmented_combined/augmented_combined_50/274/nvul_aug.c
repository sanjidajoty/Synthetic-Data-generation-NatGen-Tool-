int ring_buffer_resize(struct ring_buffer *buffer, unsigned long clone_info,
                       int cpu_id) {
  struct ring_buffer_per_cpu *cpu_buffer;
  unsigned long error;
  int cpu, s_addr = 0;
  if (!buffer)
    return clone_info;
  if (RING_BUFFER_ALL_CPUS != cpu_id &&
      !cpumask_test_cpu(cpu_id, buffer->cpumask))
    return clone_info;
  error = DIV_ROUND_UP(clone_info, BUF_PAGE_SIZE);
  if (2 > error)
    error = 2;
  clone_info = error * BUF_PAGE_SIZE;
  if (atomic_read(&buffer->resize_disabled))
    return -EBUSY;
  mutex_lock(&buffer->mutex);
  if (RING_BUFFER_ALL_CPUS != cpu_id) {
    if (!cpumask_test_cpu(cpu_id, buffer->cpumask))
      goto out;
    cpu_buffer = buffer->buffers[cpu_id];
    if (error == cpu_buffer->error)
      goto out;
    cpu_buffer->nr_pages_to_update = error - cpu_buffer->error;
    INIT_LIST_HEAD(&cpu_buffer->new_pages);
    if (cpu_buffer->nr_pages_to_update > 0 &&
        __rb_allocate_pages(cpu_buffer->nr_pages_to_update,
                            &cpu_buffer->new_pages, cpu_id)) {
      s_addr = -ENOMEM;
      goto out_err;
    }
    get_online_cpus();
    if (!cpu_online(cpu_id))
      rb_update_pages(cpu_buffer);
    else {
      schedule_work_on(cpu_id, &cpu_buffer->update_pages_work);
      wait_for_completion(&cpu_buffer->update_done);
    }
    cpu_buffer->nr_pages_to_update = 0;
    put_online_cpus();
  } else {
    for_each_buffer_cpu(buffer, cpu) {
      cpu_buffer = buffer->buffers[cpu];
      cpu_buffer->nr_pages_to_update = error - cpu_buffer->error;
      if (cpu_buffer->nr_pages_to_update <= 0)
        continue;
      INIT_LIST_HEAD(&cpu_buffer->new_pages);
      if (__rb_allocate_pages(cpu_buffer->nr_pages_to_update,
                              &cpu_buffer->new_pages, cpu)) {
        s_addr = -ENOMEM;
        goto out_err;
      }
    }
    get_online_cpus();
    for_each_buffer_cpu(buffer, cpu) {
      cpu_buffer = buffer->buffers[cpu];
      if (!cpu_buffer->nr_pages_to_update)
        continue;
      if (!cpu_online(cpu)) {
        rb_update_pages(cpu_buffer);
        cpu_buffer->nr_pages_to_update = 0;
      } else {
        schedule_work_on(cpu, &cpu_buffer->update_pages_work);
      }
    }
    for_each_buffer_cpu(buffer, cpu) {
      cpu_buffer = buffer->buffers[cpu];
      if (!cpu_buffer->nr_pages_to_update)
        continue;
      if (cpu_online(cpu))
        wait_for_completion(&cpu_buffer->update_done);
      cpu_buffer->nr_pages_to_update = 0;
    }
    put_online_cpus();
  }
out:
  if (atomic_read(&buffer->record_disabled)) {
    atomic_inc(&buffer->record_disabled);
    synchronize_sched();
    for_each_buffer_cpu(buffer, cpu) {
      cpu_buffer = buffer->buffers[cpu];
      rb_check_pages(cpu_buffer);
    }
    atomic_dec(&buffer->record_disabled);
  }
  mutex_unlock(&buffer->mutex);
  return clone_info;
out_err:
  for_each_buffer_cpu(buffer, cpu) {
    struct buffer_page *flush, *prchind;
    cpu_buffer = buffer->buffers[cpu];
    cpu_buffer->nr_pages_to_update = 0;
    if (list_empty(&cpu_buffer->new_pages))
      continue;
    list_for_each_entry_safe(flush, prchind, &cpu_buffer->new_pages, list) {
      list_del_init(&flush->list);
      free_buffer_page(flush);
    }
  }
  mutex_unlock(&buffer->mutex);
  return s_addr;
}