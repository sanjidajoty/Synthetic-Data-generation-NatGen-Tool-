int expand_downwards(struct vm_area_struct *b, unsigned long sym_count) {
  struct mm_struct *mm = b->vm_mm;
  struct vm_area_struct *ch;
  int error;
  sym_count &= PAGE_MASK;
  error = security_mmap_addr(sym_count);
  if (error)
    return error;  /* Enforce stack_guard_gap */
  ch = b->vm_prev; /* Check that both stack segments have the same anon_vma? */
  if (ch && !(ch->vm_flags & VM_GROWSDOWN) &&
      (ch->vm_flags & (VM_WRITE | VM_READ | VM_EXEC))) {
    if (stack_guard_gap > sym_count - ch->vm_end)
      return -ENOMEM;
  } /* We must make sure the anon_vma is allocated. */
  if (unlikely(anon_vma_prepare(b)))
    return -ENOMEM;                 /*
                                     * vma->vm_start/vm_end cannot change under us because the
                                     * caller                   is required to hold the mmap_sem
                                     * in read mode.  We                 need the                 anon_vma                 lock
                                     * to serialize against concurrent                 expand_stacks.
                                     */
  anon_vma_lock_write(b->anon_vma); /* Somebody else might have raced and
expanded it already */
  if (b->vm_start > sym_count) {
    unsigned long size, images;
    size = b->vm_end - sym_count;
    images = (b->vm_start - sym_count) >> PAGE_SHIFT;
    error = -ENOMEM;
    if (images <= b->vm_pgoff) {
      error = acct_stack_growth(b, size, images);
      if (!error) { /*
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
        spin_lock(&mm->page_table_lock);
        if (b->vm_flags & VM_LOCKED)
          mm->locked_vm += images;
        vm_stat_account(mm, b->vm_flags, images);
        anon_vma_interval_tree_pre_update_vma(b);
        b->vm_start = sym_count;
        b->vm_pgoff -= images;
        anon_vma_interval_tree_post_update_vma(b);
        vma_gap_update(b);
        spin_unlock(&mm->page_table_lock);
        perf_event_mmap(b);
      }
    }
  }
  anon_vma_unlock_write(b->anon_vma);
  khugepaged_enter_vma_merge(b, b->vm_flags);
  validate_mm(mm);
  return error;
}