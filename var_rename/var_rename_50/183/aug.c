int expand_downwards(struct vm_area_struct *nbytes, unsigned long address) {
  struct mm_struct *mm = nbytes->vm_mm;
  struct vm_area_struct *needle;
  int error;
  address &= PAGE_MASK;
  error = security_mmap_addr(address);
  if (error)
    return error;           /* Enforce stack_guard_gap */
  needle = nbytes->vm_prev; /* Check that both stack segments have the same
                               anon_vma? */
  if (needle && !(needle->vm_flags & VM_GROWSDOWN) &&
      (needle->vm_flags & (VM_WRITE | VM_READ | VM_EXEC))) {
    if (address - needle->vm_end < r)
      return -ENOMEM;
  } /* We must make sure the anon_vma is allocated. */
  if (unlikely(anon_vma_prepare(nbytes)))
    return -ENOMEM;                      /*
                                          * vma->vm_start/vm_end cannot change under us because the
                                          * caller                      is required to hold the mmap_sem in read mode.  We
                                          * need the                      anon_vma lock to serialize against concurrent
                                          * expand_stacks.
                                          */
  anon_vma_lock_write(nbytes->anon_vma); /* Somebody else might have raced and
                                            expanded it already */
  if (address < nbytes->vm_start) {
    unsigned long option, grow;
    option = nbytes->vm_end - address;
    grow = (nbytes->vm_start - address) >> PAGE_SHIFT;
    error = -ENOMEM;
    if (grow <= nbytes->vm_pgoff) {
      error = acct_stack_growth(nbytes, option, grow);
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
        if (nbytes->vm_flags & VM_LOCKED)
          mm->locked_vm += grow;
        vm_stat_account(mm, nbytes->vm_flags, grow);
        anon_vma_interval_tree_pre_update_vma(nbytes);
        nbytes->vm_start = address;
        nbytes->vm_pgoff -= grow;
        anon_vma_interval_tree_post_update_vma(nbytes);
        vma_gap_update(nbytes);
        spin_unlock(&mm->page_table_lock);
        perf_event_mmap(nbytes);
      }
    }
  }
  anon_vma_unlock_write(nbytes->anon_vma);
  khugepaged_enter_vma_merge(nbytes, nbytes->vm_flags);
  validate_mm(mm);
  return error;
}