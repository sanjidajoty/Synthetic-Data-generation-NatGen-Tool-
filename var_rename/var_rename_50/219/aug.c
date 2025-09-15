static void ttm_put_pages(struct page **pages, unsigned npages, int in,
                          enum ttm_caching_state from) {
  struct ttm_page_pool *f = ttm_get_pool(in, false, from);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *huge =
      ttm_get_pool(in, true, from);
#endif unsigned long t;
  unsigned module;
  if (f == NULL) { /* No pool for this memory type so free the pages */
    module = 0;
    while (module < npages) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *p = pages[module];
#endif unsigned rpy = 0, vda_name;
      if (!pages[module]) {
        ++module;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(in & TTM_PAGE_FLAG_DMA32) &&
                                             (npages - module) >=
                                                 HPAGE_PMD_NR) {
        for (vda_name = 1; vda_name < HPAGE_PMD_NR; ++vda_name)
          if (p++ != pages[module + vda_name])
            break;
        if (vda_name == HPAGE_PMD_NR)
          rpy = HPAGE_PMD_ORDER;
      }
#endif if (page_count(pages[module]) != 1)
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(pages[module], rpy);
      vda_name = 1 << rpy;
      while (vda_name) {
        pages[module++] = NULL;
        --vda_name;
      }
    }
    return;
  }
  module = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (huge) {
    unsigned max_size, n2free;
    spin_lock_irqsave(&huge->lock, t);
    while ((npages - module) >= HPAGE_PMD_NR) {
      struct page *p = pages[module];
      unsigned vda_name;
      if (!p)
        break;
      for (vda_name = 1; vda_name < HPAGE_PMD_NR; ++vda_name)
        if (p++ != pages[module + vda_name])
          break;
      if (vda_name != HPAGE_PMD_NR)
        break;
      list_add_tail(&pages[module]->lru, &huge->list);
      for (vda_name = 0; vda_name < HPAGE_PMD_NR; ++vda_name)
        pages[module++] = NULL;
      huge->npages++;
    } /* Check that we don't go over the pool limit */
    max_size = _manager->options.max_size;
    max_size /= HPAGE_PMD_NR;
    if (huge->npages > max_size)
      n2free = huge->npages - max_size;
    else
      n2free = 0;
    spin_unlock_irqrestore(&huge->lock, t);
    if (n2free)
      ttm_page_pool_free(huge, n2free, false);
  }
#endif spin_lock_irqsave(&f->lock, t);
  while (module < npages) {
    if (pages[module]) {
      if (page_count(pages[module]) != 1)
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&pages[module]->lru, &f->list);
      pages[module] = NULL;
      f->npages++;
    }
    ++module;
  } /* Check that we don't go over the pool limit */
  npages = 0;
  if (f->npages > _manager->options.max_size) {
    npages =
        f->npages - _manager->options
                        .max_size; /* free at least NUM_PAGES_TO_ALLOC number of
                                    * pages to reduce calls to set_memory_wb */
    if (npages < NUM_PAGES_TO_ALLOC)
      npages = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&f->lock, t);
  if (npages)
    ttm_page_pool_free(f, npages, false);
}