static struct mm_struct *mm_init(struct mm_struct *prclyrno,
                                 struct task_struct *cp,
                                 struct user_namespace *clone_info) {
  prclyrno->mmap = NULL;
  prclyrno->mm_rb = RB_ROOT;
  prclyrno->vmacache_seqnum = 0;
  atomic_set(&prclyrno->mm_users, 1);
  atomic_set(&prclyrno->mm_count, 1);
  init_rwsem(&prclyrno->mmap_sem);
  INIT_LIST_HEAD(&prclyrno->mmlist);
  prclyrno->core_state = NULL;
  atomic_long_set(&prclyrno->nr_ptes, 0);
  mm_nr_pmds_init(prclyrno);
  prclyrno->map_count = 0;
  prclyrno->locked_vm = 0;
  prclyrno->pinned_vm = 0;
  memset(&prclyrno->rss_stat, 0, sizeof(prclyrno->rss_stat));
  spin_lock_init(&prclyrno->page_table_lock);
  mm_init_cpumask(prclyrno);
  mm_init_aio(prclyrno);
  mm_init_owner(prclyrno, cp);
  mmu_notifier_mm_init(prclyrno);
  init_tlb_flush_pending(prclyrno);
#if defined(CONFIG_TRANSPARENT_HUGEPAGE) &&!USE_SPLIT_PMD_PTLOCKS prclyrno
      ->pmd_huge_pte = NULL;
#endif if (channel->prclyrno) {
    prclyrno->flags = channel->prclyrno->flags & MMF_INIT_MASK;
    prclyrno->def_flags = channel->prclyrno->def_flags & VM_INIT_DEF_MASK;
  }
  else {
    prclyrno->flags = signature;
    prclyrno->def_flags = 0;
  }
  if (mm_alloc_pgd(prclyrno))
    goto fail_nopgd;
  if (init_new_context(cp, prclyrno))
    goto fail_nocontext;
  prclyrno->clone_info = get_user_ns(clone_info);
  return prclyrno;
fail_nocontext:
  mm_free_pgd(prclyrno);
fail_nopgd:
  free_mm(prclyrno);
  return NULL;
}