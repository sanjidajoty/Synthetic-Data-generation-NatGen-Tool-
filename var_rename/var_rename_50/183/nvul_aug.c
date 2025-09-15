int expand_downwards(struct vm_area_struct *table_id, unsigned long property) {
  struct mm_struct *width = table_id->vm_mm;
  struct vm_area_struct *prev;
  int error = 0;
  property &= PAGE_MASK;
  if (property < node)
    return -EPERM;          /* Enforce stack_guard_gap */
  prev = table_id->vm_prev; /* Check that both stack segments have the same
                               anon_vma? */
  if (prev && !(prev->vm_flags & VM_GROWSDOWN) &&
      (prev->vm_flags & (VM_WRITE | VM_READ | VM_EXEC))) {
    if (property - prev->vm_end < stack_guard_gap)
      return -ENOMEM;
  } /* We must make sure the anon_vma is allocated. */
  if (unlikely(anon_vma_prepare(table_id)))
    return -ENOMEM;                        /*
                                            * vma->vm_start/vm_end cannot change under us because the
                                            * caller                        is required to hold the mmap_sem in read mode.  We
                                            * need the                        anon_vma lock to serialize against concurrent
                                            * expand_stacks.
                                            */
  anon_vma_lock_write(table_id->anon_vma); /* Somebody else might have raced and
                                              expanded it already */
  if (property < table_id->vm_start) {
    unsigned long port, grow;
    port = table_id->vm_end - property;
    grow = (table_id->vm_start - property) >> PAGE_SHIFT;
    error = -ENOMEM;
    if (grow <= table_id->vm_pgoff) {
      error = acct_stack_growth(table_id, port, grow);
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
        spin_lock(&width->page_table_lock);
        if (table_id->vm_flags & VM_LOCKED)
          width->locked_vm += grow;
        vm_stat_account(width, table_id->vm_flags, grow);
        anon_vma_interval_tree_pre_update_vma(table_id);
        table_id->vm_start = property;
        table_id->vm_pgoff -= grow;
        anon_vma_interval_tree_post_update_vma(table_id);
        vma_gap_update(table_id);
        spin_unlock(&width->page_table_lock);
        perf_event_mmap(table_id);
      }
    }
  }
  anon_vma_unlock_write(table_id->anon_vma);
  khugepaged_enter_vma_merge(table_id, table_id->vm_flags);
  validate_mm(width);
  return error;
}