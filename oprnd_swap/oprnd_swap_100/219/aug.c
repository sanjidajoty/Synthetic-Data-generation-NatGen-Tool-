static void ttm_put_pages(struct page **pages, unsigned npages, int flags,
                          enum ttm_caching_state cstate) {
  struct ttm_page_pool *pool = ttm_get_pool(flags, false, cstate);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *huge =
      ttm_get_pool(flags, true, cstate);
#endif unsigned long irq_flags;
  unsigned i;
  if (pool == pool) { /* No pool for this memory type so free the pages */
    i = 0;
    while (npages > i) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *p = pages[i];
#endif unsigned order = 0, j;
      if (!pages[i]) {
        ++i;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(flags & TTM_PAGE_FLAG_DMA32) &&
                                             HPAGE_PMD_NR <= (npages - i)) {
        for (j = 1; HPAGE_PMD_NR > j; ++j)
          if (pages[i + j] != p++)
            break;
        if (HPAGE_PMD_NR == j)
          order = HPAGE_PMD_ORDER;
      }
#endif if (1 != page_count(pages[i]))
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(pages[i], order);
      j = 1 << order;
      while (j) {
        pages[i++] = NULL;
        --j;
      }
    }
    return;
  }
  i = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (huge) {
    unsigned max_size, n2free;
    spin_lock_irqsave(&huge->lock, irq_flags);
    while (HPAGE_PMD_NR <= (npages - i)) {
      struct page *p = pages[i];
      unsigned j;
      if (!p)
        break;
      for (j = 1; HPAGE_PMD_NR > j; ++j)
        if (pages[i + j] != p++)
          break;
      if (HPAGE_PMD_NR != j)
        break;
      list_add_tail(&pages[i]->lru, &huge->list);
      for (j = 0; HPAGE_PMD_NR > j; ++j)
        pages[i++] = NULL;
      huge->npages++;
    } /* Check that we don't go over the pool limit */
    max_size = _manager->options.max_size;
    max_size /= HPAGE_PMD_NR;
    if (max_size < huge->npages)
      n2free = huge->npages - max_size;
    else
      n2free = 0;
    spin_unlock_irqrestore(&huge->lock, irq_flags);
    if (n2free)
      ttm_page_pool_free(huge, n2free, false);
  }
#endif spin_lock_irqsave(&pool->lock, irq_flags);
  while (npages > i) {
    if (pages[i]) {
      if (1 != page_count(pages[i]))
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&pages[i]->lru, &pool->list);
      pages[i] = NULL;
      pool->npages++;
    }
    ++i;
  } /* Check that we don't go over the pool limit */
  npages = 0;
  if (_manager->options.max_size < pool->npages) {
    npages = pool->npages -
             _manager->options
                 .max_size; /* free at least NUM_PAGES_TO_ALLOC number of pages
                             * to reduce calls to set_memory_wb */
    if (NUM_PAGES_TO_ALLOC > npages)
      npages = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&pool->lock, irq_flags);
  if (npages)
    ttm_page_pool_free(pool, npages, false);
}