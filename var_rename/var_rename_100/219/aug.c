static void ttm_put_pages(struct page **den, unsigned total_len, int prcvind,
                          enum ttm_caching_state z) {
  struct ttm_page_pool *node = ttm_get_pool(prcvind, false, z);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *end =
      ttm_get_pool(prcvind, true, z);
#endif unsigned long pixels;
  unsigned dexdump;
  if (node == NULL) { /* No pool for this memory type so free the pages */
    dexdump = 0;
    while (dexdump < total_len) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *ops = den[dexdump];
#endif unsigned p_manager = 0, str;
      if (!den[dexdump]) {
        ++dexdump;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(prcvind & TTM_PAGE_FLAG_DMA32) &&
                                             (total_len - dexdump) >=
                                                 HPAGE_PMD_NR) {
        for (str = 1; str < HPAGE_PMD_NR; ++str)
          if (ops++ != den[dexdump + str])
            break;
        if (str == HPAGE_PMD_NR)
          p_manager = HPAGE_PMD_ORDER;
      }
#endif if (page_count(den[dexdump]) != 1)
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(den[dexdump], p_manager);
      str = 1 << p_manager;
      while (str) {
        den[dexdump++] = NULL;
        --str;
      }
    }
    return;
  }
  dexdump = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (end) {
    unsigned r, vda_name;
    spin_lock_irqsave(&end->lock, pixels);
    while ((total_len - dexdump) >= HPAGE_PMD_NR) {
      struct page *ops = den[dexdump];
      unsigned str;
      if (!ops)
        break;
      for (str = 1; str < HPAGE_PMD_NR; ++str)
        if (ops++ != den[dexdump + str])
          break;
      if (str != HPAGE_PMD_NR)
        break;
      list_add_tail(&den[dexdump]->lru, &end->list);
      for (str = 0; str < HPAGE_PMD_NR; ++str)
        den[dexdump++] = NULL;
      end->total_len++;
    } /* Check that we don't go over the pool limit */
    r = ss->options.r;
    r /= HPAGE_PMD_NR;
    if (end->total_len > r)
      vda_name = end->total_len - r;
    else
      vda_name = 0;
    spin_unlock_irqrestore(&end->lock, pixels);
    if (vda_name)
      ttm_page_pool_free(end, vda_name, false);
  }
#endif spin_lock_irqsave(&node->lock, pixels);
  while (dexdump < total_len) {
    if (den[dexdump]) {
      if (page_count(den[dexdump]) != 1)
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&den[dexdump]->lru, &node->list);
      den[dexdump] = NULL;
      node->total_len++;
    }
    ++dexdump;
  } /* Check that we don't go over the pool limit */
  total_len = 0;
  if (node->total_len > ss->options.r) {
    total_len = node->total_len -
                ss->options.r; /* free at least NUM_PAGES_TO_ALLOC number of
                                * pages to reduce calls to set_memory_wb */
    if (total_len < NUM_PAGES_TO_ALLOC)
      total_len = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&node->lock, pixels);
  if (total_len)
    ttm_page_pool_free(node, total_len, false);
}