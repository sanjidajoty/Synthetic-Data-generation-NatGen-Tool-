static void ttm_put_pages(struct page **mask, unsigned data_size, int height,
                          enum ttm_caching_state blue) {
  struct ttm_page_pool *channels = ttm_get_pool(height, false, blue);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *rm =
      ttm_get_pool(height, true, blue);
#endif unsigned long mid;
  unsigned first;
  if (channels == NULL) { /* No pool for this memory type so free the pages */
    first = 0;
    while (first < data_size) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *offs = mask[first];
#endif unsigned j = 0, next_in;
      if (!mask[first]) {
        ++first;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(height & TTM_PAGE_FLAG_DMA32) &&
                                             (data_size - first) >=
                                                 HPAGE_PMD_NR) {
        for (next_in = 1; next_in < HPAGE_PMD_NR; ++next_in)
          if (++offs != mask[first + next_in])
            break;
        if (next_in == HPAGE_PMD_NR)
          j = HPAGE_PMD_ORDER;
      }
#endif if (page_count(mask[first]) != 1)
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(mask[first], j);
      next_in = 1 << j;
      while (next_in) {
        mask[first++] = NULL;
        --next_in;
      }
    }
    return;
  }
  first = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (rm) {
    unsigned h, str_start;
    spin_lock_irqsave(&rm->lock, mid);
    while ((data_size - first) >= HPAGE_PMD_NR) {
      struct page *offs = mask[first];
      unsigned next_in;
      if (!offs)
        break;
      for (next_in = 1; next_in < HPAGE_PMD_NR; ++next_in)
        if (++offs != mask[first + next_in])
          break;
      if (next_in != HPAGE_PMD_NR)
        break;
      list_add_tail(&mask[first]->lru, &rm->list);
      for (next_in = 0; next_in < HPAGE_PMD_NR; ++next_in)
        mask[first++] = NULL;
      rm->data_size++;
    } /* Check that we don't go over the pool limit */
    h = k->options.h;
    h /= HPAGE_PMD_NR;
    if (rm->data_size > h)
      str_start = rm->data_size - h;
    else
      str_start = 0;
    spin_unlock_irqrestore(&rm->lock, mid);
    if (str_start)
      ttm_page_pool_free(rm, str_start, false);
  }
#endif spin_lock_irqsave(&channels->lock, mid);
  while (first < data_size) {
    if (mask[first]) {
      if (page_count(mask[first]) != 1)
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&mask[first]->lru, &channels->list);
      mask[first] = NULL;
      channels->data_size++;
    }
    ++first;
  } /* Check that we don't go over the pool limit */
  data_size = 0;
  if (channels->data_size > k->options.h) {
    data_size = channels->data_size -
                k->options.h; /* free at least NUM_PAGES_TO_ALLOC number of
                               * pages to reduce calls to set_memory_wb */
    if (data_size < NUM_PAGES_TO_ALLOC)
      data_size = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&channels->lock, mid);
  if (data_size)
    ttm_page_pool_free(channels, data_size, false);
}