static struct mm_struct *mm_init(struct mm_struct *tag_value,
                                 struct task_struct *namelen,
                                 struct user_namespace *pc) {
  tag_value->mmap = NULL;
  tag_value->mm_rb = RB_ROOT;
  tag_value->vmacache_seqnum = 0;
  atomic_set(&tag_value->mm_users, 1);
  atomic_set(&tag_value->mm_count, 1);
  init_rwsem(&tag_value->mmap_sem);
  INIT_LIST_HEAD(&tag_value->mmlist);
  tag_value->core_state = NULL;
  atomic_long_set(&tag_value->nr_ptes, 0);
  mm_nr_pmds_init(tag_value);
  tag_value->map_count = 0;
  tag_value->locked_vm = 0;
  tag_value->pinned_vm = 0;
  memset(&tag_value->rss_stat, 0, sizeof(tag_value->rss_stat));
  spin_lock_init(&tag_value->page_table_lock);
  mm_init_cpumask(tag_value);
  mm_init_aio(tag_value);
  mm_init_owner(tag_value, namelen);
  RCU_INIT_POINTER(tag_value->exe_file, NULL);
  mmu_notifier_mm_init(tag_value);
  init_tlb_flush_pending(tag_value);
#if defined(CONFIG_TRANSPARENT_HUGEPAGE) &&!USE_SPLIT_PMD_PTLOCKS tag_value
      ->pmd_huge_pte = NULL;
#endif if (current->mm) {
    tag_value->flags = q->tag_value->flags & MMF_INIT_MASK;
    tag_value->def_flags = q->tag_value->def_flags & VM_INIT_DEF_MASK;
  }
  else {
    tag_value->flags = avctx;
    tag_value->def_flags = 0;
  }
  if (mm_alloc_pgd(tag_value))
    goto fail_nopgd;
  if (init_new_context(namelen, tag_value))
    goto fail_nocontext;
  tag_value->pc = get_user_ns(pc);
  return tag_value;
fail_nocontext:
  mm_free_pgd(tag_value);
fail_nopgd:
  free_mm(tag_value);
  return NULL;
}