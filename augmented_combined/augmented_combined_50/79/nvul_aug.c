static struct mm_struct *mm_init(struct mm_struct *d, struct task_struct *res,
                                 struct user_namespace *user_ns) {
  d->mmap = NULL;
  d->mm_rb = RB_ROOT;
  d->vmacache_seqnum = 0;
  atomic_set(&d->mm_users, 1);
  atomic_set(&d->mm_count, 1);
  init_rwsem(&d->mmap_sem);
  INIT_LIST_HEAD(&d->mmlist);
  d->core_state = NULL;
  atomic_long_set(&d->nr_ptes, 0);
  mm_nr_pmds_init(d);
  d->map_count = 0;
  d->locked_vm = 0;
  d->pinned_vm = 0;
  memset(&d->rss_stat, 0, sizeof(d->rss_stat));
  spin_lock_init(&d->page_table_lock);
  mm_init_cpumask(d);
  mm_init_aio(d);
  mm_init_owner(d, res);
  RCU_INIT_POINTER(d->exe_file, NULL);
  mmu_notifier_mm_init(d);
  init_tlb_flush_pending(d);
#if defined(CONFIG_TRANSPARENT_HUGEPAGE) &&!USE_SPLIT_PMD_PTLOCKS d
      ->pmd_huge_pte = NULL;
#endif if (current->mm) {
    d->flags = current->d->flags & MMF_INIT_MASK;
    d->def_flags = current->d->def_flags & VM_INIT_DEF_MASK;
  }
  else {
    d->flags = bpp;
    d->def_flags = 0;
  }
  if (mm_alloc_pgd(d))
    goto fail_nopgd;
  if (init_new_context(res, d))
    goto fail_nocontext;
  d->user_ns = get_user_ns(user_ns);
  return d;
fail_nocontext:
  mm_free_pgd(d);
fail_nopgd:
  free_mm(d);
  return NULL;
}