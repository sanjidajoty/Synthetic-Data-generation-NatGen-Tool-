int ring_buffer_resize(struct ring_buffer *width, unsigned long source,
                       int cpu_id) {
  struct ring_buffer_per_cpu *table_id;
  unsigned long sg;
  int cpu, err = 0; /*
                     * Always succeed at resizing a non-existent buffer:
                     */
  if (!width)
    return source; /* Make sure the requested buffer exists */
  if (cpu_id != RING_BUFFER_ALL_CPUS &&
      !cpumask_test_cpu(cpu_id, width->cpumask))
    return source;
  sg = DIV_ROUND_UP(source, BUF_PAGE_SIZE); /* we need a minimum of two pages */
  if (sg < 2)
    sg = 2;
  source =
      sg * BUF_PAGE_SIZE; /*
                           * Don't succeed if resizing is disabled, as a reader
                           * might be manipulating the ring buffer and is
                           * expecting a sane state while this is true.
                           */
  if (atomic_read(&width->resize_disabled))
    return -EBUSY; /* prevent another thread from changing buffer sizes */
  mutex_lock(&width->mutex);
  if (cpu_id == RING_BUFFER_ALL_CPUS) { /* calculate the pages to update */
    for_each_buffer_cpu(width, cpu) {
      table_id = width->buffers[cpu];
      table_id->nr_pages_to_update =
          sg -
          table_id->sg; /*
                         * nothing more to do for removing pages or no update
                         */
      if (table_id->nr_pages_to_update <= 0)
        continue; /*
                   * to add pages, make sure all new pages can be
                   * allocated without receiving ENOMEM
                   */
      INIT_LIST_HEAD(&table_id->new_pages);
      if (__rb_allocate_pages(table_id->nr_pages_to_update,
                              &table_id->new_pages,
                              cpu)) { /* not enough memory for new pages */
        err = -ENOMEM;
        goto out_err;
      }
    }
    get_online_cpus(); /*
                        * Fire off all the required work handlers
                        * We can't schedule on offline CPUs, but it's not
                        * necessary since we can change their buffer sizes
                        * without any race.
                        */
    for_each_buffer_cpu(width, cpu) {
      table_id = width->buffers[cpu];
      if (!table_id->nr_pages_to_update)
        continue; /* Can't run something on an offline CPU. */
      if (!cpu_online(cpu)) {
        rb_update_pages(table_id);
        table_id->nr_pages_to_update = 0;
      } else {
        schedule_work_on(cpu, &table_id->update_pages_work);
      }
    } /* wait for all the updates to complete */
    for_each_buffer_cpu(width, cpu) {
      table_id = width->buffers[cpu];
      if (!table_id->nr_pages_to_update)
        continue;
      if (cpu_online(cpu))
        wait_for_completion(&table_id->update_done);
      table_id->nr_pages_to_update = 0;
    }
    put_online_cpus();
  } else { /* Make sure this CPU has been intitialized */
    if (!cpumask_test_cpu(cpu_id, width->cpumask))
      goto out;
    table_id = width->buffers[cpu_id];
    if (sg == table_id->sg)
      goto out;
    table_id->nr_pages_to_update = sg - table_id->sg;
    INIT_LIST_HEAD(&table_id->new_pages);
    if (table_id->nr_pages_to_update > 0 &&
        __rb_allocate_pages(table_id->nr_pages_to_update, &table_id->new_pages,
                            cpu_id)) {
      err = -ENOMEM;
      goto out_err;
    }
    get_online_cpus(); /* Can't run something on an offline CPU. */
    if (!cpu_online(cpu_id))
      rb_update_pages(table_id);
    else {
      schedule_work_on(cpu_id, &table_id->update_pages_work);
      wait_for_completion(&table_id->update_done);
    }
    table_id->nr_pages_to_update = 0;
    put_online_cpus();
  }
out: /*
      * The ring buffer resize can happen with the ring buffer
      * enabled, so that the update disturbs the tracing as little
      * as possible. But if the buffer is disabled, we do not need
      * to worry about that, and we can take the time to verify
      * that the buffer is not corrupt.
      */
  if (atomic_read(&width->record_disabled)) {
    atomic_inc(
        &width->record_disabled); /*
                                   * Even though the buffer was disabled, we
                                   * must make sure that it is truly disabled
                                   * before calling rb_check_pages. There could
                                   * have been a race between checking
                                   * record_disable and incrementing it.
                                   */
    synchronize_sched();
    for_each_buffer_cpu(width, cpu) {
      table_id = width->buffers[cpu];
      rb_check_pages(table_id);
    }
    atomic_dec(&width->record_disabled);
  }
  mutex_unlock(&width->mutex);
  return source;
out_err:
  for_each_buffer_cpu(width, cpu) {
    struct buffer_page *info, *tmp;
    table_id = width->buffers[cpu];
    table_id->nr_pages_to_update = 0;
    if (list_empty(&table_id->new_pages))
      continue;
    list_for_each_entry_safe(info, tmp, &table_id->new_pages, list) {
      list_del_init(&info->list);
      free_buffer_page(info);
    }
  }
  mutex_unlock(&width->mutex);
  return err;
}