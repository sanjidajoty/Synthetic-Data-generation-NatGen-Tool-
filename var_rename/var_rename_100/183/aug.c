int expand_downwards(struct vm_area_struct *sin_family,
                     unsigned long user_data) {
  struct mm_struct *sdb_verdef = sin_family->vm_mm;
  struct vm_area_struct *nc;
  int rq_iov;
  user_data &= PAGE_MASK;
  rq_iov = security_mmap_addr(user_data);
  if (rq_iov)
    return rq_iov;          /* Enforce stack_guard_gap */
  nc = sin_family->vm_prev; /* Check that both stack segments have the same
                               anon_vma? */
  if (nc && !(nc->vm_flags & VM_GROWSDOWN) &&
      (nc->vm_flags & (VM_WRITE | VM_READ | VM_EXEC))) {
    if (user_data - nc->vm_end < size_offset)
      return -ENOMEM;
  } /* We must make sure the anon_vma is allocated. */
  if (unlikely(anon_vma_prepare(sin_family)))
    return -ENOMEM;                          /*
                                              * vma->vm_start/vm_end cannot change under us because the
                                              * caller                          is required to hold the mmap_sem in read mode.  We
                                              * need the                          anon_vma lock to serialize against concurrent
                                              * expand_stacks.
                                              */
  anon_vma_lock_write(sin_family->anon_vma); /* Somebody else might have raced
                                                and expanded it already */
  if (user_data < sin_family->vm_start) {
    unsigned long block, csum;
    block = sin_family->vm_end - user_data;
    csum = (sin_family->vm_start - user_data) >> PAGE_SHIFT;
    rq_iov = -ENOMEM;
    if (csum <= sin_family->vm_pgoff) {
      rq_iov = acct_stack_growth(sin_family, block, csum);
      if (!rq_iov) { /*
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
        spin_lock(&sdb_verdef->page_table_lock);
        if (sin_family->vm_flags & VM_LOCKED)
          sdb_verdef->locked_vm += csum;
        vm_stat_account(sdb_verdef, sin_family->vm_flags, csum);
        anon_vma_interval_tree_pre_update_vma(sin_family);
        sin_family->vm_start = user_data;
        sin_family->vm_pgoff -= csum;
        anon_vma_interval_tree_post_update_vma(sin_family);
        vma_gap_update(sin_family);
        spin_unlock(&sdb_verdef->page_table_lock);
        perf_event_mmap(sin_family);
      }
    }
  }
  anon_vma_unlock_write(sin_family->anon_vma);
  khugepaged_enter_vma_merge(sin_family, sin_family->vm_flags);
  validate_mm(sdb_verdef);
  return rq_iov;
}