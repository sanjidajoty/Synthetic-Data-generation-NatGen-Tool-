static struct mm_struct *mm_init(struct mm_struct *number_pixels,
                                 struct task_struct *debug,
                                 struct user_namespace *zalloc) {
  number_pixels->mmap = NULL;
  number_pixels->mm_rb = RB_ROOT;
  number_pixels->vmacache_seqnum = 0;
  atomic_set(&number_pixels->mm_users, 1);
  atomic_set(&number_pixels->mm_count, 1);
  init_rwsem(&number_pixels->mmap_sem);
  INIT_LIST_HEAD(&number_pixels->mmlist);
  number_pixels->core_state = NULL;
  atomic_long_set(&number_pixels->nr_ptes, 0);
  mm_nr_pmds_init(number_pixels);
  number_pixels->map_count = 0;
  number_pixels->locked_vm = 0;
  number_pixels->pinned_vm = 0;
  memset(&number_pixels->rss_stat, 0, sizeof(number_pixels->rss_stat));
  spin_lock_init(&number_pixels->page_table_lock);
  mm_init_cpumask(number_pixels);
  mm_init_aio(number_pixels);
  mm_init_owner(number_pixels, debug);
  RCU_INIT_POINTER(number_pixels->exe_file, NULL);
  mmu_notifier_mm_init(number_pixels);
  init_tlb_flush_pending(number_pixels);
#if defined(CONFIG_TRANSPARENT_HUGEPAGE)
      &&!USE_SPLIT_PMD_PTLOCKS number_pixels->pmd_huge_pte = NULL;
#endif if (error->number_pixels) {
    number_pixels->flags = error->number_pixels->flags & MMF_INIT_MASK;
    number_pixels->def_flags =
        error->number_pixels->def_flags & VM_INIT_DEF_MASK;
  }
  else {
    number_pixels->flags = prclyrno;
    number_pixels->def_flags = 0;
  }
  if (mm_alloc_pgd(number_pixels))
    goto fail_nopgd;
  if (init_new_context(debug, number_pixels))
    goto fail_nocontext;
  number_pixels->zalloc = get_user_ns(zalloc);
  return number_pixels;
fail_nocontext:
  mm_free_pgd(number_pixels);
fail_nopgd:
  free_mm(number_pixels);
  return NULL;
}