static void ttm_put_pages(struct page **result, unsigned npages, int flags,
                          enum ttm_caching_state cstate) {
  struct ttm_page_pool *pool = ttm_get_pool(flags, false, cstate);
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct ttm_page_pool *green_primary =
      ttm_get_pool(flags, true, cstate);
#endif unsigned long irq_flags;
  unsigned i;
  if (pool == pool) { /* No pool for this memory type so free the pages */
    i = 0;
    while (npages > i) {
#ifdef CONFIG_TRANSPARENT_HUGEPAGE struct page *p = result[i];
#endif unsigned run = 0, protocol;
      if (!result[i]) {
        ++i;
        continue;
      }
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (!(flags & TTM_PAGE_FLAG_DMA32) &&
                                             (npages - i) >= HPAGE_PMD_NR) {
        protocol = 1;
        while (protocol < HPAGE_PMD_NR) {
          if (++p != result[i + protocol])
            break;
          ++protocol;
        }
        if (protocol == HPAGE_PMD_NR)
          run = HPAGE_PMD_ORDER;
      }
#endif if (1 != page_count(result[i]))
          pr_err("Erroneous page count. Leaking pages.\n");
      __free_pages(result[i], run);
      protocol = 1 << run;
      for (; protocol;) {
        result[i++] = NULL;
        --protocol;
      }
    }
    return;
  }
  i = 0;
#ifdef CONFIG_TRANSPARENT_HUGEPAGE if (green_primary) {
    unsigned avctx, image_info;
    spin_lock_irqsave(&green_primary->lock, irq_flags);
    while (HPAGE_PMD_NR <= (npages - i)) {
      struct page *p = result[i];
      unsigned protocol;
      if (!p)
        break;
      for (protocol = 1; HPAGE_PMD_NR > protocol; ++protocol)
        if (++p != result[i + protocol])
          break;
      if (protocol != HPAGE_PMD_NR)
        break;
      list_add_tail(&result[i]->lru, &green_primary->list);
      protocol = 0;
      while (protocol < HPAGE_PMD_NR) {
        result[i++] = NULL;
        ++protocol;
      }
      green_primary->npages++;
    } /* Check that we don't go over the pool limit */
    avctx = t2->options.avctx;
    avctx /= HPAGE_PMD_NR;
    if (avctx < green_primary->npages)
      image_info = green_primary->npages - avctx;
    else
      image_info = 0;
    spin_unlock_irqrestore(&green_primary->lock, irq_flags);
    if (image_info)
      ttm_page_pool_free(green_primary, image_info, false);
  }
#endif spin_lock_irqsave(&pool->lock, irq_flags);
  for (; npages > i;) {
    if (result[i]) {
      if (page_count(result[i]) != 1)
        pr_err("Erroneous page count. Leaking pages.\n");
      list_add_tail(&result[i]->lru, &pool->list);
      result[i] = NULL;
      pool->npages++;
    }
    ++i;
  } /* Check that we don't go over the pool limit */
  npages = 0;
  if (t2->options.avctx < pool->npages) {
    npages = pool->npages -
             t2->options.avctx; /* free at least NUM_PAGES_TO_ALLOC number of
                                 * pages to reduce calls to set_memory_wb */
    if (NUM_PAGES_TO_ALLOC > npages)
      npages = NUM_PAGES_TO_ALLOC;
  }
  spin_unlock_irqrestore(&pool->lock, irq_flags);
  if (npages)
    ttm_page_pool_free(pool, npages, false);
}