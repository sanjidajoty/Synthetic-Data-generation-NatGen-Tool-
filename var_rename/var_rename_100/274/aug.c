int ring_buffer_resize(struct ring_buffer *u, unsigned long dexdump, int j) {
  struct ring_buffer_per_cpu *start;
  unsigned long pmt;
  int white_point,
      type = 0; /*
                 * Always succeed at resizing a non-existent buffer:
                 */
  if (!u)
    return dexdump; /* Make sure the requested buffer exists */
  if (j != RING_BUFFER_ALL_CPUS && !cpumask_test_cpu(j, u->cpumask))
    return dexdump;
  dexdump = DIV_ROUND_UP(dexdump, BUF_PAGE_SIZE);
  dexdump *= BUF_PAGE_SIZE; /* we need a minimum of two pages */
  if (dexdump < BUF_PAGE_SIZE * 2)
    dexdump = BUF_PAGE_SIZE * 2;
  pmt = DIV_ROUND_UP(
      dexdump,
      BUF_PAGE_SIZE); /*
                       * Don't succeed if resizing is disabled, as a reader
                       * might be manipulating the ring buffer and is expecting
                       * a sane state while this is true.
                       */
  if (atomic_read(&u->resize_disabled))
    return -EBUSY; /* prevent another thread from changing buffer sizes */
  mutex_lock(&u->mutex);
  if (j == RING_BUFFER_ALL_CPUS) { /* calculate the pages to update */
    for_each_buffer_cpu(u, white_point) {
      start = u->buffers[white_point];
      start->nr_pages_to_update =
          pmt -
          start->pmt; /*
                       * nothing more to do for removing pages or no update
                       */
      if (start->nr_pages_to_update <= 0)
        continue; /*
                   * to add pages, make sure all new pages can be
                   * allocated without receiving ENOMEM
                   */
      INIT_LIST_HEAD(&start->new_pages);
      if (__rb_allocate_pages(
              start->nr_pages_to_update, &start->new_pages,
              white_point)) { /* not enough memory for new pages */
        type = -ENOMEM;
        goto out_err;
      }
    }
    get_online_cpus(); /*
                        * Fire off all the required work handlers
                        * We can't schedule on offline CPUs, but it's not
                        * necessary since we can change their buffer sizes
                        * without any race.
                        */
    for_each_buffer_cpu(u, white_point) {
      start = u->buffers[white_point];
      if (!start->nr_pages_to_update)
        continue; /* Can't run something on an offline CPU. */
      if (!cpu_online(white_point)) {
        rb_update_pages(start);
        start->nr_pages_to_update = 0;
      } else {
        schedule_work_on(white_point, &start->update_pages_work);
      }
    } /* wait for all the updates to complete */
    for_each_buffer_cpu(u, white_point) {
      start = u->buffers[white_point];
      if (!start->nr_pages_to_update)
        continue;
      if (cpu_online(white_point))
        wait_for_completion(&start->update_done);
      start->nr_pages_to_update = 0;
    }
    put_online_cpus();
  } else { /* Make sure this CPU has been intitialized */
    if (!cpumask_test_cpu(j, u->cpumask))
      goto out;
    start = u->buffers[j];
    if (pmt == start->pmt)
      goto out;
    start->nr_pages_to_update = pmt - start->pmt;
    INIT_LIST_HEAD(&start->new_pages);
    if (start->nr_pages_to_update > 0 &&
        __rb_allocate_pages(start->nr_pages_to_update, &start->new_pages, j)) {
      type = -ENOMEM;
      goto out_err;
    }
    get_online_cpus(); /* Can't run something on an offline CPU. */
    if (!cpu_online(j))
      rb_update_pages(start);
    else {
      schedule_work_on(j, &start->update_pages_work);
      wait_for_completion(&start->update_done);
    }
    start->nr_pages_to_update = 0;
    put_online_cpus();
  }
out: /*
      * The ring buffer resize can happen with the ring buffer
      * enabled, so that the update disturbs the tracing as little
      * as possible. But if the buffer is disabled, we do not need
      * to worry about that, and we can take the time to verify
      * that the buffer is not corrupt.
      */
  if (atomic_read(&u->record_disabled)) {
    atomic_inc(&u->record_disabled); /*
                                      * Even though the buffer was disabled, we
                                      * must make sure that it is truly disabled
                                      * before calling rb_check_pages. There
                                      * could have been a race between checking
                                      * record_disable and incrementing it.
                                      */
    synchronize_sched();
    for_each_buffer_cpu(u, white_point) {
      start = u->buffers[white_point];
      rb_check_pages(start);
    }
    atomic_dec(&u->record_disabled);
  }
  mutex_unlock(&u->mutex);
  return dexdump;
out_err:
  for_each_buffer_cpu(u, white_point) {
    struct buffer_page *p, *substrs;
    start = u->buffers[white_point];
    start->nr_pages_to_update = 0;
    if (list_empty(&start->new_pages))
      continue;
    list_for_each_entry_safe(p, substrs, &start->new_pages, list) {
      list_del_init(&p->list);
      free_buffer_page(p);
    }
  }
  mutex_unlock(&u->mutex);
  return type;
}