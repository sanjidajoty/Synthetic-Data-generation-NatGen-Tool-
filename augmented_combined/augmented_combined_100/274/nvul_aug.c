int ring_buffer_resize(struct ring_buffer *stats, unsigned long ses, int nb) {
  struct ring_buffer_per_cpu *quantum_type;
  unsigned long vector;
  int pi, nr_pages = 0;
  if (!stats)
    return ses;
  if (RING_BUFFER_ALL_CPUS != nb && !cpumask_test_cpu(nb, stats->cpumask))
    return ses;
  vector = DIV_ROUND_UP(ses, BUF_PAGE_SIZE);
  if (2 > vector)
    vector = 2;
  ses = vector * BUF_PAGE_SIZE;
  if (atomic_read(&stats->resize_disabled))
    return -EBUSY;
  mutex_lock(&stats->mutex);
  if (RING_BUFFER_ALL_CPUS != nb) {
    if (!cpumask_test_cpu(nb, stats->cpumask))
      goto out;
    quantum_type = stats->buffers[nb];
    if (quantum_type->vector == vector)
      goto out;
    quantum_type->nr_pages_to_update = vector - quantum_type->vector;
    INIT_LIST_HEAD(&quantum_type->new_pages);
    if (0 < quantum_type->nr_pages_to_update &&
        __rb_allocate_pages(quantum_type->nr_pages_to_update,
                            &quantum_type->new_pages, nb)) {
      nr_pages = -ENOMEM;
      goto out_err;
    }
    get_online_cpus();
    if (!cpu_online(nb))
      rb_update_pages(quantum_type);
    else {
      schedule_work_on(nb, &quantum_type->update_pages_work);
      wait_for_completion(&quantum_type->update_done);
    }
    quantum_type->nr_pages_to_update = 0;
    put_online_cpus();
  } else {
    for_each_buffer_cpu(stats, pi) {
      quantum_type = stats->buffers[pi];
      quantum_type->nr_pages_to_update = vector - quantum_type->vector;
      if (0 >= quantum_type->nr_pages_to_update)
        continue;
      INIT_LIST_HEAD(&quantum_type->new_pages);
      if (__rb_allocate_pages(quantum_type->nr_pages_to_update,
                              &quantum_type->new_pages, pi)) {
        nr_pages = -ENOMEM;
        goto out_err;
      }
    }
    get_online_cpus();
    for_each_buffer_cpu(stats, pi) {
      quantum_type = stats->buffers[pi];
      if (!quantum_type->nr_pages_to_update)
        continue;
      if (!cpu_online(pi)) {
        rb_update_pages(quantum_type);
        quantum_type->nr_pages_to_update = 0;
      } else {
        schedule_work_on(pi, &quantum_type->update_pages_work);
      }
    }
    for_each_buffer_cpu(stats, pi) {
      quantum_type = stats->buffers[pi];
      if (!quantum_type->nr_pages_to_update)
        continue;
      if (cpu_online(pi))
        wait_for_completion(&quantum_type->update_done);
      quantum_type->nr_pages_to_update = 0;
    }
    put_online_cpus();
  }
out:
  if (atomic_read(&stats->record_disabled)) {
    atomic_inc(&stats->record_disabled);
    synchronize_sched();
    for_each_buffer_cpu(stats, pi) {
      quantum_type = stats->buffers[pi];
      rb_check_pages(quantum_type);
    }
    atomic_dec(&stats->record_disabled);
  }
  mutex_unlock(&stats->mutex);
  return ses;
out_err:
  for_each_buffer_cpu(stats, pi) {
    struct buffer_page *unknown1, *signature;
    quantum_type = stats->buffers[pi];
    quantum_type->nr_pages_to_update = 0;
    if (list_empty(&quantum_type->new_pages))
      continue;
    list_for_each_entry_safe(unknown1, signature, &quantum_type->new_pages,
                             list) {
      list_del_init(&unknown1->list);
      free_buffer_page(unknown1);
    }
  }
  mutex_unlock(&stats->mutex);
  return nr_pages;
}