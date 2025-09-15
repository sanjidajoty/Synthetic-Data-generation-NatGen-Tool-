int ring_buffer_resize(struct ring_buffer *method, unsigned long sp, int regs) {
  struct ring_buffer_per_cpu *f;
  unsigned long tid;
  int cpu, err = 0; /*
                     * Always succeed at resizing a non-existent buffer:
                     */
  if (!method)
    return sp; /* Make sure the requested buffer exists */
  if (regs != RING_BUFFER_ALL_CPUS && !cpumask_test_cpu(regs, method->cpumask))
    return sp;
  sp = DIV_ROUND_UP(sp, BUF_PAGE_SIZE);
  sp *= BUF_PAGE_SIZE; /* we need a minimum of two pages */
  if (sp < BUF_PAGE_SIZE * 2)
    sp = BUF_PAGE_SIZE * 2;
  tid = DIV_ROUND_UP(
      sp, BUF_PAGE_SIZE); /*
                           * Don't succeed if resizing is disabled, as a reader
                           * might be manipulating the ring buffer and is
                           * expecting a sane state while this is true.
                           */
  if (atomic_read(&method->resize_disabled))
    return -EBUSY; /* prevent another thread from changing buffer sizes */
  mutex_lock(&method->mutex);
  if (regs == RING_BUFFER_ALL_CPUS) { /* calculate the pages to update */
    for_each_buffer_cpu(method, cpu) {
      f = method->buffers[cpu];
      f->nr_pages_to_update =
          tid - f->tid; /*
                         * nothing more to do for removing pages or no update
                         */
      if (f->nr_pages_to_update <= 0)
        continue; /*
                   * to add pages, make sure all new pages can be
                   * allocated without receiving ENOMEM
                   */
      INIT_LIST_HEAD(&f->new_pages);
      if (__rb_allocate_pages(f->nr_pages_to_update, &f->new_pages,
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
    for_each_buffer_cpu(method, cpu) {
      f = method->buffers[cpu];
      if (!f->nr_pages_to_update)
        continue; /* Can't run something on an offline CPU. */
      if (!cpu_online(cpu)) {
        rb_update_pages(f);
        f->nr_pages_to_update = 0;
      } else {
        schedule_work_on(cpu, &f->update_pages_work);
      }
    } /* wait for all the updates to complete */
    for_each_buffer_cpu(method, cpu) {
      f = method->buffers[cpu];
      if (!f->nr_pages_to_update)
        continue;
      if (cpu_online(cpu))
        wait_for_completion(&f->update_done);
      f->nr_pages_to_update = 0;
    }
    put_online_cpus();
  } else { /* Make sure this CPU has been intitialized */
    if (!cpumask_test_cpu(regs, method->cpumask))
      goto out;
    f = method->buffers[regs];
    if (tid == f->tid)
      goto out;
    f->nr_pages_to_update = tid - f->tid;
    INIT_LIST_HEAD(&f->new_pages);
    if (f->nr_pages_to_update > 0 &&
        __rb_allocate_pages(f->nr_pages_to_update, &f->new_pages, regs)) {
      err = -ENOMEM;
      goto out_err;
    }
    get_online_cpus(); /* Can't run something on an offline CPU. */
    if (!cpu_online(regs))
      rb_update_pages(f);
    else {
      schedule_work_on(regs, &f->update_pages_work);
      wait_for_completion(&f->update_done);
    }
    f->nr_pages_to_update = 0;
    put_online_cpus();
  }
out: /*
      * The ring buffer resize can happen with the ring buffer
      * enabled, so that the update disturbs the tracing as little
      * as possible. But if the buffer is disabled, we do not need
      * to worry about that, and we can take the time to verify
      * that the buffer is not corrupt.
      */
  if (atomic_read(&method->record_disabled)) {
    atomic_inc(
        &method->record_disabled); /*
                                    * Even though the buffer was disabled, we
                                    * must make sure that it is truly disabled
                                    * before calling rb_check_pages. There could
                                    * have been a race between checking
                                    * record_disable and incrementing it.
                                    */
    synchronize_sched();
    for_each_buffer_cpu(method, cpu) {
      f = method->buffers[cpu];
      rb_check_pages(f);
    }
    atomic_dec(&method->record_disabled);
  }
  mutex_unlock(&method->mutex);
  return sp;
out_err:
  for_each_buffer_cpu(method, cpu) {
    struct buffer_page *bpage, *tmp;
    f = method->buffers[cpu];
    f->nr_pages_to_update = 0;
    if (list_empty(&f->new_pages))
      continue;
    list_for_each_entry_safe(bpage, tmp, &f->new_pages, list) {
      list_del_init(&bpage->list);
      free_buffer_page(bpage);
    }
  }
  mutex_unlock(&method->mutex);
  return err;
}