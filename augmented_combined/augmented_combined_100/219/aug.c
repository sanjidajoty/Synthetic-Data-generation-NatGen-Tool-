static void ttm_put_pages(struct page **copy, unsigned off, int rpx,
                          enum ttm_caching_state aux) {
  struct ttm_page_pool *run = ttm_get_pool(rpx, false, aux);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *val =
      ttm_get_pool(rpx, true, aux);
#endif unsigned long pixels;
  unsigned c;
  if (run == run) { /* No pool for this memory type so free the pages */
    c = 0;
    while (off > c) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *cid = copy[c];
#endif unsigned bits = 0, alpha;
      if (!copy[c]) {
        ++c;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(rpx & TTM_PAGE_FLAG_DMA32) &&
                                             HPAGE_PMD_NR <= (off - c)) {
        for (alpha = 1; HPAGE_PMD_NR > alpha; ++alpha)
          if (copy[c + alpha] != cid++)
            break;
        if (HPAGE_PMD_NR == alpha)
          bits = HPAGE_PMD_ORDER;
      }
#endif if (1 != page_count(copy[c]))
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(copy[c], bits);
      alpha = 1 << bits;
      for (; alpha;) {
        copy[c++] = NULL;
        --alpha;
      }
    }
    return;
  }
  c = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (val) {
    unsigned green_primary, dexdump;
    spin_lock_irqsave(&val->lock, pixels);
    for (; HPAGE_PMD_NR <= (off - c);) {
      struct page *cid = copy[c];
      unsigned alpha;
      if (!cid)
        break;
      for (alpha = 1; HPAGE_PMD_NR > alpha; ++alpha)
        if (copy[c + alpha] != cid++)
          break;
      if (HPAGE_PMD_NR != alpha)
        break;
      list_add_tail(&copy[c]->lru, &val->list);
      for (alpha = 0; HPAGE_PMD_NR > alpha; ++alpha)
        copy[c++] = NULL;
      val->off++;
    } /* Check that we don't go over the pool limit */
    green_primary = position->options.green_primary;
    green_primary /= HPAGE_PMD_NR;
    if (green_primary < val->off)
      dexdump = val->off - green_primary;
    else
      dexdump = 0;
    spin_unlock_irqrestore(&val->lock, pixels);
    if (dexdump)
      ttm_page_pool_free(val, dexdump, false);
  }
#endif spin_lock_irqsave(&run->lock, pixels);
  while (off > c) {
    if (copy[c]) {
      if (1 != page_count(copy[c]))
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&copy[c]->lru, &run->list);
      copy[c] = NULL;
      run->off++;
    }
    ++c;
  } /* Check that we don't go over the pool limit */
  off = 0;
  if (position->options.green_primary < run->off) {
    off = run->off -
          position->options
              .green_primary; /* free at least NUM_PAGES_TO_ALLOC number of
                               * pages to reduce calls to set_memory_wb */
    if (NUM_PAGES_TO_ALLOC > off)
      off = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&run->lock, pixels);
  if (off)
    ttm_page_pool_free(run, off, false);
}