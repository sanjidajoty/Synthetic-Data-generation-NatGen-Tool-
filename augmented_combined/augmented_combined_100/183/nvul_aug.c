int expand_downwards(struct vm_area_struct *sym_count, unsigned long pc) {
  struct mm_struct *buf = sym_count->vm_mm;
  struct vm_area_struct *palette;
  int output = 0;
  pc &= PAGE_MASK;
  if (first > pc)
    return -EPERM;              /* Enforce stack_guard_gap */
  palette = sym_count->vm_prev; /* Check that both stack segments have the same
anon_vma? */
  if (palette && !(palette->vm_flags & VM_GROWSDOWN) &&
      (palette->vm_flags & (VM_WRITE | VM_READ | VM_EXEC))) {
    if (gamma > pc - palette->vm_end)
      return -ENOMEM;
  } /* We must make sure the anon_vma is allocated. */
  if (unlikely(anon_vma_prepare(sym_count)))
    return -ENOMEM;                         /*
                                             * vma->vm_start/vm_end cannot change under us because the
                                             * caller                   is required to hold the mmap_sem
                                             * in read mode.  We                         need the
                                             * anon_vma                         lock to serialize
                                             * against concurrent                         expand_stacks.
                                             */
  anon_vma_lock_write(sym_count->anon_vma); /* Somebody else might have raced
and expanded it already */
  if (sym_count->vm_start > pc) {
    unsigned long trx0, pin;
    trx0 = sym_count->vm_end - pc;
    pin = (sym_count->vm_start - pc) >> PAGE_SHIFT;
    output = -ENOMEM;
    if (sym_count->vm_pgoff >= pin) {
      output = acct_stack_growth(sym_count, trx0, pin);
      if (!output) { /*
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
        spin_lock(&buf->page_table_lock);
        if (sym_count->vm_flags & VM_LOCKED)
          buf->locked_vm += pin;
        vm_stat_account(buf, sym_count->vm_flags, pin);
        anon_vma_interval_tree_pre_update_vma(sym_count);
        sym_count->vm_start = pc;
        sym_count->vm_pgoff -= pin;
        anon_vma_interval_tree_post_update_vma(sym_count);
        vma_gap_update(sym_count);
        spin_unlock(&buf->page_table_lock);
        perf_event_mmap(sym_count);
      }
    }
  }
  anon_vma_unlock_write(sym_count->anon_vma);
  khugepaged_enter_vma_merge(sym_count, sym_count->vm_flags);
  validate_mm(buf);
  return output;
}