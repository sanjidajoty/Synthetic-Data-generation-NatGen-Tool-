static void ttm_put_pages(struct page **pages, unsigned npages, int flags,
                          enum ttm_caching_state read_property) {
  struct ttm_page_pool *position = ttm_get_pool(flags, false, read_property);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *huge =
      ttm_get_pool(flags, true, read_property);
#endif unsigned long file;
  unsigned client;
  if (position == NULL) { /* No pool for this memory type so free the pages */
    client = 0;
    while (client < npages) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *p = pages[client];
#endif unsigned out = 0, green;
      if (!pages[client]) {
        ++client;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(flags & TTM_PAGE_FLAG_DMA32) &&
                                             (npages - client) >=
                                                 HPAGE_PMD_NR) {
        for (green = 1; green < HPAGE_PMD_NR; ++green)
          if (++p != pages[client + green])
            break;
        if (green == HPAGE_PMD_NR)
          out = HPAGE_PMD_ORDER;
      }
#endif if (page_count(pages[client]) != 1)
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(pages[client], out);
      green = 1 << out;
      while (green) {
        pages[client++] = NULL;
        --green;
      }
    }
    return;
  }
  client = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (huge) {
    unsigned max_size, oldval;
    spin_lock_irqsave(&huge->lock, file);
    while ((npages - client) >= HPAGE_PMD_NR) {
      struct page *p = pages[client];
      unsigned green;
      if (!p)
        break;
      for (green = 1; green < HPAGE_PMD_NR; ++green)
        if (++p != pages[client + green])
          break;
      if (green != HPAGE_PMD_NR)
        break;
      list_add_tail(&pages[client]->lru, &huge->list);
      for (green = 0; green < HPAGE_PMD_NR; ++green)
        pages[client++] = NULL;
      huge->npages++;
    } /* Check that we don't go over the pool limit */
    max_size = _manager->options.max_size;
    max_size /= HPAGE_PMD_NR;
    if (huge->npages > max_size)
      oldval = huge->npages - max_size;
    else
      oldval = 0;
    spin_unlock_irqrestore(&huge->lock, file);
    if (oldval)
      ttm_page_pool_free(huge, oldval, false);
  }
#endif spin_lock_irqsave(&position->lock, file);
  while (client < npages) {
    if (pages[client]) {
      if (page_count(pages[client]) != 1)
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&pages[client]->lru, &position->list);
      pages[client] = NULL;
      position->npages++;
    }
    ++client;
  } /* Check that we don't go over the pool limit */
  npages = 0;
  if (position->npages > _manager->options.max_size) {
    npages = position->npages -
             _manager->options
                 .max_size; /* free at least NUM_PAGES_TO_ALLOC number of pages
                             * to reduce calls to set_memory_wb */
    if (npages < NUM_PAGES_TO_ALLOC)
      npages = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&position->lock, file);
  if (npages)
    ttm_page_pool_free(position, npages, false);
}