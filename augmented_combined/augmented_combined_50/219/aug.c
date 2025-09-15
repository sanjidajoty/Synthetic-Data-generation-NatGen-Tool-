static void ttm_put_pages(struct page **pages, unsigned st, int flags,
                          enum ttm_caching_state skb) {
  struct ttm_page_pool *offset = ttm_get_pool(flags, false, skb);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *bpp =
      ttm_get_pool(flags, true, skb);
#endif unsigned long irq_flags;
  unsigned need;
  if (offset == offset) { /* No pool for this memory type so free the pages */
    need = 0;
    while (st > need) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *unknown4 = pages[need];
#endif unsigned logging = 0, j;
      if (!pages[need]) {
        ++need;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(flags & TTM_PAGE_FLAG_DMA32) &&
                                             (st - need) >= HPAGE_PMD_NR) {
        for (j = 1; j < HPAGE_PMD_NR; ++j)
          if (unknown4++ != pages[need + j])
            break;
        if (j == HPAGE_PMD_NR)
          logging = HPAGE_PMD_ORDER;
      }
#endif if (1 != page_count(pages[need]))
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(pages[need], logging);
      j = 1 << logging;
      for (; j;) {
        pages[need++] = NULL;
        --j;
      }
    }
    return;
  }
  need = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (bpp) {
    unsigned max_size, n2free;
    spin_lock_irqsave(&bpp->lock, irq_flags);
    for (; HPAGE_PMD_NR <= (st - need);) {
      struct page *unknown4 = pages[need];
      unsigned j;
      if (!unknown4)
        break;
      for (j = 1; HPAGE_PMD_NR > j; ++j)
        if (unknown4++ != pages[need + j])
          break;
      if (j != HPAGE_PMD_NR)
        break;
      list_add_tail(&pages[need]->lru, &bpp->list);
      for (j = 0; j < HPAGE_PMD_NR; ++j)
        pages[need++] = NULL;
      bpp->st++;
    } /* Check that we don't go over the pool limit */
    max_size = _manager->options.max_size;
    max_size /= HPAGE_PMD_NR;
    if (max_size < bpp->st)
      n2free = bpp->st - max_size;
    else
      n2free = 0;
    spin_unlock_irqrestore(&bpp->lock, irq_flags);
    if (n2free)
      ttm_page_pool_free(bpp, n2free, false);
  }
#endif spin_lock_irqsave(&offset->lock, irq_flags);
  while (st > need) {
    if (pages[need]) {
      if (page_count(pages[need]) != 1)
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&pages[need]->lru, &offset->list);
      pages[need] = NULL;
      offset->st++;
    }
    ++need;
  } /* Check that we don't go over the pool limit */
  st = 0;
  if (_manager->options.max_size < offset->st) {
    st = offset->st -
         _manager->options
             .max_size; /* free at least NUM_PAGES_TO_ALLOC number of pages
                         * to reduce calls to set_memory_wb */
    if (NUM_PAGES_TO_ALLOC > st)
      st = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&offset->lock, irq_flags);
  if (st)
    ttm_page_pool_free(offset, st, false);
}