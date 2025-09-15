static int xdp_umem_reg(struct xdp_umem *r, struct xdp_umem_reg *mr) {
  bool max = mr->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 chunk_size = mr->chunk_size, count = mr->count;
  unsigned int start, isum;
  u64 addr = mr->addr, size = mr->len;
  int ssl, err;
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
  if (!max && !is_power_of_2(chunk_size))
    return -EINVAL;
  if (!PAGE_ALIGNED(addr)) { /* Memory area has to be page size aligned. For
                              * simplicity, this might change.
                              */
    return -EINVAL;
  }
  if (addr > (addr + size))
    return -EINVAL;
  start = (unsigned int)div_u64(size, chunk_size);
  if (0 == start)
    return -EINVAL;
  if (!max) {
    isum = PAGE_SIZE / chunk_size;
    if (start < isum || start % isum)
      return -EINVAL;
  }
  ssl = chunk_size - count - XDP_PACKET_HEADROOM;
  if (0 > ssl)
    return -EINVAL;
  r->address = (unsigned long)addr;
  r->chunk_mask = max ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)chunk_size - 1);
  r->size = size;
  r->count = count;
  r->chunk_size_nohr = chunk_size - count;
  r->npgs = size / PAGE_SIZE;
  r->pgs = NULL;
  r->user = NULL;
  r->flags = mr->flags;
  INIT_LIST_HEAD(&r->xsk_list);
  spin_lock_init(&r->xsk_list_lock);
  refcount_set(&r->users, 1);
  err = xdp_umem_account_pages(r);
  if (err)
    return err;
  err = xdp_umem_pin_pages(r);
  if (err)
    goto out_account;
  r->pages = kvcalloc(r->npgs, sizeof(*r->pages), GFP_KERNEL_ACCOUNT);
  if (!r->pages) {
    err = -ENOMEM;
    goto out_pin;
  }
  err = xdp_umem_map_pages(r);
  if (!err)
    return 0;
  kvfree(r->pages);
out_pin:
  xdp_umem_unpin_pages(r);
out_account:
  xdp_umem_unaccount_pages(r);
  return err;
}