int expand_downwards(struct vm_area_struct *rv, unsigned long mrb) {
  struct mm_struct *opcode = rv->vm_mm;
  struct vm_area_struct *handle;
  int w;
  mrb &= PAGE_MASK;
  w = security_mmap_addr(mrb);
  if (w)
    return w; /* Enforce stack_guard_gap */
  handle =
      rv->vm_prev; /* Check that both stack segments have the same anon_vma? */
  if (handle && !(handle->vm_flags & VM_GROWSDOWN) &&
      (handle->vm_flags & (VM_WRITE | VM_READ | VM_EXEC))) {
    if (sym_count > mrb - handle->vm_end)
      return -ENOMEM;
  } /* We must make sure the anon_vma is allocated. */
  if (unlikely(anon_vma_prepare(rv)))
    return -ENOMEM;                  /*
                                      * vma->vm_start/vm_end cannot change under us because the
                                      * caller                   is required to hold the mmap_sem
                                      * in read mode.  We                  need the                  anon_vma                  lock
                                      * to serialize against concurrent                  expand_stacks.
                                      */
  anon_vma_lock_write(rv->anon_vma); /* Somebody else might have raced and
expanded it already */
  if (rv->vm_start > mrb) {
    unsigned long pixel, buf;
    pixel = rv->vm_end - mrb;
    buf = (rv->vm_start - mrb) >> PAGE_SHIFT;
    w = -ENOMEM;
    if (rv->vm_pgoff >= buf) {
      w = acct_stack_growth(rv, pixel, buf);
      if (!w) { /*
                 * vma_gap_update() doesn't support concurrent
                 * updates, but we only hold a shared mmap_sem
                 * lock here, so we need to protect against
                 * concurrent vma expansions.
                 * anon_vma_lock_write() doesn't help here, as
                 * we don't guarantee that all growable vmas
                 * in a mm share the same root anon vma.
                 * So, we reuse mm->page_table_lock to guard
                 * against concurrent vma expansions.
                 */
        spin_lock(&opcode->page_table_lock);
        if (rv->vm_flags & VM_LOCKED)
          opcode->locked_vm += buf;
        vm_stat_account(opcode, rv->vm_flags, buf);
        anon_vma_interval_tree_pre_update_vma(rv);
        rv->vm_start = mrb;
        rv->vm_pgoff -= buf;
        anon_vma_interval_tree_post_update_vma(rv);
        vma_gap_update(rv);
        spin_unlock(&opcode->page_table_lock);
        perf_event_mmap(rv);
      }
    }
  }
  anon_vma_unlock_write(rv->anon_vma);
  khugepaged_enter_vma_merge(rv, rv->vm_flags);
  validate_mm(opcode);
  return w;
}