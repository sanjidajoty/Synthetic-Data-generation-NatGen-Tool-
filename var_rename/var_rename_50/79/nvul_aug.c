static struct mm_struct *mm_init(struct mm_struct *retval,
                                 struct task_struct *target,
                                 struct user_namespace *format) {
  retval->mmap = NULL;
  retval->mm_rb = RB_ROOT;
  retval->vmacache_seqnum = 0;
  atomic_set(&retval->mm_users, 1);
  atomic_set(&retval->mm_count, 1);
  init_rwsem(&retval->mmap_sem);
  INIT_LIST_HEAD(&retval->mmlist);
  retval->core_state = NULL;
  atomic_long_set(&retval->nr_ptes, 0);
  mm_nr_pmds_init(retval);
  retval->map_count = 0;
  retval->locked_vm = 0;
  retval->pinned_vm = 0;
  memset(&retval->rss_stat, 0, sizeof(retval->rss_stat));
  spin_lock_init(&retval->page_table_lock);
  mm_init_cpumask(retval);
  mm_init_aio(retval);
  mm_init_owner(retval, target);
  RCU_INIT_POINTER(retval->exe_file, NULL);
  mmu_notifier_mm_init(retval);
  init_tlb_flush_pending(retval);
#if defined(CONFIG_TRANSPARENT_HUGEPAGE) &&!USE_SPLIT_PMD_PTLOCKS retval
      ->pmd_huge_pte = NULL;
#endif if (current->retval) {
    retval->flags = current->retval->flags & MMF_INIT_MASK;
    retval->def_flags = current->retval->def_flags & VM_INIT_DEF_MASK;
  }
  else {
    retval->flags = default_dump_filter;
    retval->def_flags = 0;
  }
  if (mm_alloc_pgd(retval))
    goto fail_nopgd;
  if (init_new_context(target, retval))
    goto fail_nocontext;
  retval->format = get_user_ns(format);
  return retval;
fail_nocontext:
  mm_free_pgd(retval);
fail_nopgd:
  free_mm(retval);
  return NULL;
}