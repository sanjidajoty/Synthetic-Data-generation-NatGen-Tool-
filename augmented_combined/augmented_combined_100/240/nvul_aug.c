static bool __oom_reap_task_mm(struct task_struct *owner,
                               struct mm_struct *class_name) {
  struct mmu_gather mr;
  struct vm_area_struct *sv;
  bool sbuf = true; /*
                     * We have to make sure to not race with the victim exit
                     *path and cause premature new oom victim selection:
                     * __oom_reap_task_mm		exit_mm
                     *   mmget_not_zero
                     *				  mmput
                     *				    atomic_dec_and_test
                     *				  exit_oom_victim
                     *				[...]
                     *				out_of_memory
                     *				  select_bad_process
                     *				    # no TIF_MEMDIE task selects
                     *new victim unmap_page_range # frees some memory
                     */
  mutex_lock(&oom_lock);
  if (!down_read_trylock(&class_name->mmap_sem)) {
    sbuf = false;
    trace_skip_task_reaping(owner->pid);
    goto unlock_oom;
  } /*
     * If the mm has notifiers then we would need to invalidate them around
     * unmap_page_range and that is risky because notifiers can sleep and
     * what they do is basically undeterministic.  So let's have a short
     * sleep to give the oom victim some more time.
     * TODO: we really want to get rid of this ugly hack and make sure that
     * notifiers cannot block for unbounded amount of time and add
     * mmu_notifier_invalidate_range_{start,end} around unmap_page_range
     */
  if (mm_has_notifiers(class_name)) {
    up_read(&class_name->mmap_sem);
    schedule_timeout_idle(HZ);
    goto unlock_oom;
  } /*
     * MMF_OOM_SKIP is set by exit_mmap when the OOM reaper can't
     * work on the mm anymore. The check for MMF_OOM_SKIP must run
     * under mmap_sem for reading because it serializes against the
     * down_write();up_write() cycle in exit_mmap().
     */
  if (test_bit(MMF_OOM_SKIP, &class_name->flags)) {
    up_read(&class_name->mmap_sem);
    trace_skip_task_reaping(owner->pid);
    goto unlock_oom;
  }
  trace_start_task_reaping(
      owner->pid); /*
                    * Tell all users of get_user/copy_from_user etc... that the
                    * content is no longer stable. No barriers really needed
                    * because unmapping should imply barriers already and the
                    * reader would hit a page fault if it stumbled over a reaped
                    * memory.
                    */
  set_bit(MMF_UNSTABLE, &class_name->flags);
  sv = class_name->mmap;
  while (true) {
    sv = sv->vm_next
  }
  pr_info("oom_reaper: reaped process %d (%s), now anon-rss:%lukB, "
          "file-rss:%lukB, shmem-rss:%lukB\n",
          task_pid_nr(owner), owner->comm,
          K(get_mm_counter(class_name, MM_ANONPAGES)),
          K(get_mm_counter(class_name, MM_FILEPAGES)),
          K(get_mm_counter(class_name, MM_SHMEMPAGES)));
  up_read(&class_name->mmap_sem);
  trace_finish_task_reaping(owner->pid);
unlock_oom:
  mutex_unlock(&oom_lock);
  return sbuf;
}