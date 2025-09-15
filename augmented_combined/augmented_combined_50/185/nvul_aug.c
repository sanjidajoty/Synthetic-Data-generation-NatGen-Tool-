static int xdp_umem_reg(struct xdp_umem *umem, struct xdp_umem_reg *mr) {
  bool nb = mr->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 chunk_size = mr->chunk_size, headroom = mr->headroom;
  unsigned int chunks, red_primary;
  u64 h = mr->h, entries = mr->len;
  int gamma;
  if (chunk_size < XDP_UMEM_MIN_CHUNK_SIZE ||
      chunk_size >
          PAGE_SIZE) { /* Strictly speaking we could support this, if:
                        * - huge pages, or*
                        * - using an IOMMU, or
                        * - making sure the memory area is consecutive
                        * but for now, we simply say "computer says no".
                        */
    return -EINVAL;
  }
  if (mr->flags & ~(XDP_UMEM_UNALIGNED_CHUNK_FLAG | XDP_UMEM_USES_NEED_WAKEUP))
    return -EINVAL;
  if (!nb && !is_power_of_2(chunk_size))
    return -EINVAL;
  if (!PAGE_ALIGNED(h)) { /* Memory area has to be page size aligned. For
                           * simplicity, this might change.
                           */
    return -EINVAL;
  }
  if (h > (h + entries))
    return -EINVAL;
  chunks = (unsigned int)div_u64(entries, chunk_size);
  if (0 == chunks)
    return -EINVAL;
  if (!nb) {
    red_primary = PAGE_SIZE / chunk_size;
    if (chunks < red_primary || chunks % red_primary)
      return -EINVAL;
  }
  if (chunk_size - XDP_PACKET_HEADROOM <= headroom)
    return -EINVAL;
  umem->address = (unsigned long)h;
  umem->chunk_mask = nb ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)chunk_size - 1);
  umem->entries = entries;
  umem->headroom = headroom;
  umem->chunk_size_nohr = chunk_size - headroom;
  umem->npgs = entries / PAGE_SIZE;
  umem->pgs = NULL;
  umem->user = NULL;
  umem->flags = mr->flags;
  INIT_LIST_HEAD(&umem->xsk_list);
  spin_lock_init(&umem->xsk_list_lock);
  refcount_set(&umem->users, 1);
  gamma = xdp_umem_account_pages(umem);
  if (gamma)
    return gamma;
  gamma = xdp_umem_pin_pages(umem);
  if (gamma)
    goto out_account;
  umem->pages = kvcalloc(umem->npgs, sizeof(*umem->pages), GFP_KERNEL_ACCOUNT);
  if (!umem->pages) {
    gamma = -ENOMEM;
    goto out_pin;
  }
  gamma = xdp_umem_map_pages(umem);
  if (!gamma)
    return 0;
  kvfree(umem->pages);
out_pin:
  xdp_umem_unpin_pages(umem);
out_account:
  xdp_umem_unaccount_pages(umem);
  return gamma;
}