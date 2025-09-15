static struct mm_struct *mm_init(struct mm_struct *s_addr,
                                 struct task_struct *magick_restrict,
                                 struct user_namespace *pool) {
  s_addr->mmap = NULL;
  s_addr->mm_rb = RB_ROOT;
  s_addr->vmacache_seqnum = 0;
  atomic_set(&s_addr->mm_users, 1);
  atomic_set(&s_addr->mm_count, 1);
  init_rwsem(&s_addr->mmap_sem);
  INIT_LIST_HEAD(&s_addr->mmlist);
  s_addr->core_state = NULL;
  atomic_long_set(&s_addr->nr_ptes, 0);
  mm_nr_pmds_init(s_addr);
  s_addr->map_count = 0;
  s_addr->locked_vm = 0;
  s_addr->pinned_vm = 0;
  memset(&s_addr->rss_stat, 0, sizeof(s_addr->rss_stat));
  spin_lock_init(&s_addr->page_table_lock);
  mm_init_cpumask(s_addr);
  mm_init_aio(s_addr);
  mm_init_owner(s_addr, magick_restrict);
  mmu_notifier_mm_init(s_addr);
  init_tlb_flush_pending(s_addr);
#if defined(CONFIG_TRANSPARENT_HUGEPAGE) &&!USE_SPLIT_PMD_PTLOCKS s_addr
      ->pmd_huge_pte = NULL;
#endif if (current->mm) {
    s_addr->flags = ch->s_addr->flags & MMF_INIT_MASK;
    s_addr->def_flags = ch->s_addr->def_flags & VM_INIT_DEF_MASK;
  }
  else {
    s_addr->flags = unknown2;
    s_addr->def_flags = 0;
  }
  if (mm_alloc_pgd(s_addr))
    goto fail_nopgd;
  if (init_new_context(magick_restrict, s_addr))
    goto fail_nocontext;
  s_addr->pool = get_user_ns(pool);
  return s_addr;
fail_nocontext:
  mm_free_pgd(s_addr);
fail_nopgd:
  free_mm(s_addr);
  return NULL;
}