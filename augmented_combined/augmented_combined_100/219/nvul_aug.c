static void ttm_put_pages(struct page **rpx, unsigned sc, int priv,
                          enum ttm_caching_state endian) {
  struct ttm_page_pool *y1 = ttm_get_pool(priv, false, endian);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *entry =
      ttm_get_pool(priv, true, endian);
#endif unsigned long str_start;
  unsigned nb_sections;
  if (y1 == y1) { /* No pool for this memory type so free the pages */
    nb_sections = 0;
    while (sc > nb_sections) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *res = rpx[nb_sections];
#endif unsigned swap = 0, start;
      if (!rpx[nb_sections]) {
        ++nb_sections;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(priv & TTM_PAGE_FLAG_DMA32) &&
                                             HPAGE_PMD_NR <=
                                                 (sc - nb_sections)) {
        start = 1;
        while (HPAGE_PMD_NR > start) {
          if (rpx[nb_sections + start] != ++res)
            break;
          ++start;
        }
        if (HPAGE_PMD_NR == start)
          swap = HPAGE_PMD_ORDER;
      }
#endif if (1 != page_count(rpx[nb_sections]))
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(rpx[nb_sections], swap);
      start = 1 << swap;
      for (; start;) {
        rpx[nb_sections++] = NULL;
        --start;
      }
    }
    return;
  }
  nb_sections = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (entry) {
    unsigned aux, avail_out;
    spin_lock_irqsave(&entry->lock, str_start);
    while (HPAGE_PMD_NR <= (sc - nb_sections)) {
      struct page *res = rpx[nb_sections];
      unsigned start;
      if (!res)
        break;
      for (start = 1; HPAGE_PMD_NR > start; ++start)
        if (rpx[nb_sections + start] != ++res)
          break;
      if (HPAGE_PMD_NR != start)
        break;
      list_add_tail(&rpx[nb_sections]->lru, &entry->list);
      start = 0;
      while (HPAGE_PMD_NR > start) {
        rpx[nb_sections++] = NULL;
        ++start;
      }
      entry->sc++;
    } /* Check that we don't go over the pool limit */
    aux = tiff->options.aux;
    aux /= HPAGE_PMD_NR;
    if (aux < entry->sc)
      avail_out = entry->sc - aux;
    else
      avail_out = 0;
    spin_unlock_irqrestore(&entry->lock, str_start);
    if (avail_out)
      ttm_page_pool_free(entry, avail_out, false);
  }
#endif spin_lock_irqsave(&y1->lock, str_start);
  for (; sc > nb_sections;) {
    if (rpx[nb_sections]) {
      if (1 != page_count(rpx[nb_sections]))
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&rpx[nb_sections]->lru, &y1->list);
      rpx[nb_sections] = NULL;
      y1->sc++;
    }
    ++nb_sections;
  } /* Check that we don't go over the pool limit */
  sc = 0;
  if (tiff->options.aux < y1->sc) {
    sc = y1->sc -
         tiff->options.aux; /* free at least NUM_PAGES_TO_ALLOC number of pages
                             * to reduce calls to set_memory_wb */
    if (NUM_PAGES_TO_ALLOC > sc)
      sc = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&y1->lock, str_start);
  if (sc)
    ttm_page_pool_free(y1, sc, false);
}