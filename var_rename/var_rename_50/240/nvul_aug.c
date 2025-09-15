static bool __oom_reap_task_mm(struct task_struct *v,
                               struct mm_struct *__user) {
  struct mmu_gather pdev;
  struct vm_area_struct *vma;
  bool ret = true; /*
                    * We have to make sure to not race with the victim exit path
                    * and cause premature new oom victim selection:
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
  if (!down_read_trylock(&__user->mmap_sem)) {
    ret = false;
    trace_skip_task_reaping(v->pid);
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
  if (mm_has_notifiers(__user)) {
    up_read(&__user->mmap_sem);
    schedule_timeout_idle(HZ);
    goto unlock_oom;
  } /*
     * MMF_OOM_SKIP is set by exit_mmap when the OOM reaper can't
     * work on the mm anymore. The check for MMF_OOM_SKIP must run
     * under mmap_sem for reading because it serializes against the
     * down_write();up_write() cycle in exit_mmap().
     */
  if (test_bit(MMF_OOM_SKIP, &__user->flags)) {
    up_read(&__user->mmap_sem);
    trace_skip_task_reaping(v->pid);
    goto unlock_oom;
  }
  trace_start_task_reaping(
      v->pid); /*
                * Tell all users of get_user/copy_from_user etc... that the
                * content is no longer stable. No barriers really needed because
                * unmapping should imply barriers already and the reader would
                * hit a page fault if it stumbled over a reaped memory.
                */
  set_bit(MMF_UNSTABLE, &__user->flags);
  for (vma = __user->mmap; vma; vma = vma->vm_next) {
    if (!can_madv_dontneed_vma(vma))
      continue; /*
                 * Only anonymous pages have a good chance to be dropped
                 * without additional steps which we cannot afford as we
                 * are OOM already.
                 *
                 * We do not even care about fs backed pages because all
                 * which are reclaimable have already been reclaimed and
                 * we do not want to block exit_mmap by keeping mm ref
                 * count elevated without a good reason.
                 */
    if (vma_is_anonymous(vma) || !(vma->vm_flags & VM_SHARED)) {
      tlb_gather_mmu(&pdev, __user, vma->vm_start, vma->vm_end);
      unmap_page_range(&pdev, vma, vma->vm_start, vma->vm_end, NULL);
      tlb_finish_mmu(&pdev, vma->vm_start, vma->vm_end);
    }
  }
  pr_info("oom_reaper: reaped process %d (%s), now anon-rss:%lukB, "
          "file-rss:%lukB, shmem-rss:%lukB\n",
          task_pid_nr(v), v->comm, K(get_mm_counter(__user, MM_ANONPAGES)),
          K(get_mm_counter(__user, MM_FILEPAGES)),
          K(get_mm_counter(__user, MM_SHMEMPAGES)));
  up_read(&__user->mmap_sem);
  trace_finish_task_reaping(v->pid);
unlock_oom:
  mutex_unlock(&oom_lock);
  return ret;
}