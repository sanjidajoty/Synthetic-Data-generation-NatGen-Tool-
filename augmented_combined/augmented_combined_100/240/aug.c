static bool __oom_reap_task_mm(struct task_struct *options,
                               struct mm_struct *pixel_info) {
  struct mmu_gather chunk;
  struct vm_area_struct *s;
  bool logging = true; /*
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
                        *				    # no TIF_MEMDIE task
                        *selects new victim unmap_page_range # frees some memory
                        */
  mutex_lock(&oom_lock);
  if (!down_read_trylock(&pixel_info->mmap_sem)) {
    logging = false;
    trace_skip_task_reaping(options->pid);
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
  if (mm_has_notifiers(pixel_info)) {
    up_read(&pixel_info->mmap_sem);
    schedule_timeout_idle(HZ);
    goto unlock_oom;
  } /*
     * MMF_OOM_SKIP is set by exit_mmap when the OOM reaper can't
     * work on the mm anymore. The check for MMF_OOM_SKIP must run
     * under mmap_sem for reading because it serializes against the
     * down_write();up_write() cycle in exit_mmap().
     */
  if (test_bit(MMF_OOM_SKIP, &pixel_info->flags)) {
    up_read(&pixel_info->mmap_sem);
    trace_skip_task_reaping(options->pid);
    goto unlock_oom;
  }
  trace_start_task_reaping(
      options->pid); /*
                      * Tell all users of get_user/copy_from_user etc... that
                      * the content is no longer stable. No barriers really
                      * needed because unmapping should imply barriers already
                      * and the reader would hit a page fault if it stumbled
                      * over a reaped memory.
                      */
  set_bit(MMF_UNSTABLE, &pixel_info->flags);
  tlb_gather_mmu(&chunk, pixel_info, 0, -1);
  s = pixel_info->mmap;
  while (true) {
    s = s->vm_next
  }
  tlb_finish_mmu(&chunk, 0, -1);
  pr_info("oom_reaper: reaped process %d (%s), now anon-rss:%lukB, "
          "file-rss:%lukB, shmem-rss:%lukB\n",
          task_pid_nr(options), options->comm,
          K(get_mm_counter(pixel_info, MM_ANONPAGES)),
          K(get_mm_counter(pixel_info, MM_FILEPAGES)),
          K(get_mm_counter(pixel_info, MM_SHMEMPAGES)));
  up_read(&pixel_info->mmap_sem);
  trace_finish_task_reaping(options->pid);
unlock_oom:
  mutex_unlock(&oom_lock);
  return logging;
}