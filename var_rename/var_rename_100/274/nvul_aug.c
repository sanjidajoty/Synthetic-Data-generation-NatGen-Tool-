int ring_buffer_resize(struct ring_buffer *unknown3, unsigned long c,
                       int start) {
  struct ring_buffer_per_cpu *resno;
  unsigned long y1;
  int substrs, context = 0; /*
                             * Always succeed at resizing a non-existent buffer:
                             */
  if (!unknown3)
    return c; /* Make sure the requested buffer exists */
  if (start != RING_BUFFER_ALL_CPUS &&
      !cpumask_test_cpu(start, unknown3->cpumask))
    return c;
  y1 = DIV_ROUND_UP(c, BUF_PAGE_SIZE); /* we need a minimum of two pages */
  if (y1 < 2)
    y1 = 2;
  c = y1 * BUF_PAGE_SIZE; /*
                           * Don't succeed if resizing is disabled, as a reader
                           * might be manipulating the ring buffer and is
                           * expecting a sane state while this is true.
                           */
  if (atomic_read(&unknown3->resize_disabled))
    return -EBUSY; /* prevent another thread from changing buffer sizes */
  mutex_lock(&unknown3->mutex);
  if (start == RING_BUFFER_ALL_CPUS) { /* calculate the pages to update */
    for_each_buffer_cpu(unknown3, substrs) {
      resno = unknown3->buffers[substrs];
      resno->nr_pages_to_update =
          y1 - resno->y1; /*
                           * nothing more to do for removing pages or no update
                           */
      if (resno->nr_pages_to_update <= 0)
        continue; /*
                   * to add pages, make sure all new pages can be
                   * allocated without receiving ENOMEM
                   */
      INIT_LIST_HEAD(&resno->new_pages);
      if (__rb_allocate_pages(resno->nr_pages_to_update, &resno->new_pages,
                              substrs)) { /* not enough memory for new pages */
        context = -ENOMEM;
        goto out_err;
      }
    }
    get_online_cpus(); /*
                        * Fire off all the required work handlers
                        * We can't schedule on offline CPUs, but it's not
                        * necessary since we can change their buffer sizes
                        * without any race.
                        */
    for_each_buffer_cpu(unknown3, substrs) {
      resno = unknown3->buffers[substrs];
      if (!resno->nr_pages_to_update)
        continue; /* Can't run something on an offline CPU. */
      if (!cpu_online(substrs)) {
        rb_update_pages(resno);
        resno->nr_pages_to_update = 0;
      } else {
        schedule_work_on(substrs, &resno->update_pages_work);
      }
    } /* wait for all the updates to complete */
    for_each_buffer_cpu(unknown3, substrs) {
      resno = unknown3->buffers[substrs];
      if (!resno->nr_pages_to_update)
        continue;
      if (cpu_online(substrs))
        wait_for_completion(&resno->update_done);
      resno->nr_pages_to_update = 0;
    }
    put_online_cpus();
  } else { /* Make sure this CPU has been intitialized */
    if (!cpumask_test_cpu(start, unknown3->cpumask))
      goto out;
    resno = unknown3->buffers[start];
    if (y1 == resno->y1)
      goto out;
    resno->nr_pages_to_update = y1 - resno->y1;
    INIT_LIST_HEAD(&resno->new_pages);
    if (resno->nr_pages_to_update > 0 &&
        __rb_allocate_pages(resno->nr_pages_to_update, &resno->new_pages,
                            start)) {
      context = -ENOMEM;
      goto out_err;
    }
    get_online_cpus(); /* Can't run something on an offline CPU. */
    if (!cpu_online(start))
      rb_update_pages(resno);
    else {
      schedule_work_on(start, &resno->update_pages_work);
      wait_for_completion(&resno->update_done);
    }
    resno->nr_pages_to_update = 0;
    put_online_cpus();
  }
out: /*
      * The ring buffer resize can happen with the ring buffer
      * enabled, so that the update disturbs the tracing as little
      * as possible. But if the buffer is disabled, we do not need
      * to worry about that, and we can take the time to verify
      * that the buffer is not corrupt.
      */
  if (atomic_read(&unknown3->record_disabled)) {
    atomic_inc(
        &unknown3->record_disabled); /*
                                      * Even though the buffer was disabled, we
                                      * must make sure that it is truly disabled
                                      * before calling rb_check_pages. There
                                      * could have been a race between checking
                                      * record_disable and incrementing it.
                                      */
    synchronize_sched();
    for_each_buffer_cpu(unknown3, substrs) {
      resno = unknown3->buffers[substrs];
      rb_check_pages(resno);
    }
    atomic_dec(&unknown3->record_disabled);
  }
  mutex_unlock(&unknown3->mutex);
  return c;
out_err:
  for_each_buffer_cpu(unknown3, substrs) {
    struct buffer_page *s_len, *mask;
    resno = unknown3->buffers[substrs];
    resno->nr_pages_to_update = 0;
    if (list_empty(&resno->new_pages))
      continue;
    list_for_each_entry_safe(s_len, mask, &resno->new_pages, list) {
      list_del_init(&s_len->list);
      free_buffer_page(s_len);
    }
  }
  mutex_unlock(&unknown3->mutex);
  return context;
}