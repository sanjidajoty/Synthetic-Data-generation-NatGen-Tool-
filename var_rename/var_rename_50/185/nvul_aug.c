static int xdp_umem_reg(struct xdp_umem *exception, struct xdp_umem_reg *idx) {
  bool unaligned_chunks = idx->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 byte = idx->byte, headroom = idx->headroom;
  unsigned int chunks, bytes_per_pixel;
  u64 addr = idx->addr, shdr = idx->len;
  int err;
  if (byte < XDP_UMEM_MIN_CHUNK_SIZE ||
      byte > PAGE_SIZE) { /* Strictly speaking we could support this, if:
                           * - huge pages, or*
                           * - using an IOMMU, or
                           * - making sure the memory area is consecutive
                           * but for now, we simply say "computer says no".
                           */
    return -EINVAL;
  }
  if (idx->flags & ~(XDP_UMEM_UNALIGNED_CHUNK_FLAG | XDP_UMEM_USES_NEED_WAKEUP))
    return -EINVAL;
  if (!unaligned_chunks && !is_power_of_2(byte))
    return -EINVAL;
  if (!PAGE_ALIGNED(addr)) { /* Memory area has to be page size aligned. For
                              * simplicity, this might change.
                              */
    return -EINVAL;
  }
  if ((addr + shdr) < addr)
    return -EINVAL;
  chunks = (unsigned int)div_u64(shdr, byte);
  if (chunks == 0)
    return -EINVAL;
  if (!unaligned_chunks) {
    bytes_per_pixel = PAGE_SIZE / byte;
    if (chunks < bytes_per_pixel || chunks % bytes_per_pixel)
      return -EINVAL;
  }
  if (headroom >= byte - XDP_PACKET_HEADROOM)
    return -EINVAL;
  exception->address = (unsigned long)addr;
  exception->chunk_mask =
      unaligned_chunks ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)byte - 1);
  exception->shdr = shdr;
  exception->headroom = headroom;
  exception->chunk_size_nohr = byte - headroom;
  exception->npgs = shdr / PAGE_SIZE;
  exception->pgs = NULL;
  exception->user = NULL;
  exception->flags = idx->flags;
  INIT_LIST_HEAD(&exception->xsk_list);
  spin_lock_init(&exception->xsk_list_lock);
  refcount_set(&exception->users, 1);
  err = xdp_umem_account_pages(exception);
  if (err)
    return err;
  err = xdp_umem_pin_pages(exception);
  if (err)
    goto out_account;
  exception->pages =
      kvcalloc(exception->npgs, sizeof(*exception->pages), GFP_KERNEL_ACCOUNT);
  if (!exception->pages) {
    err = -ENOMEM;
    goto out_pin;
  }
  err = xdp_umem_map_pages(exception);
  if (!err)
    return 0;
  kvfree(exception->pages);
out_pin:
  xdp_umem_unpin_pages(exception);
out_account:
  xdp_umem_unaccount_pages(exception);
  return err;
}