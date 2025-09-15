static int xdp_umem_reg(struct xdp_umem *first, struct xdp_umem_reg *code) {
  bool w = code->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 c = code->c, compno = code->compno;
  unsigned int pin, override;
  u64 mid = code->mid, next_in = code->len;
  int pixel;
  if (c < XDP_UMEM_MIN_CHUNK_SIZE ||
      c > PAGE_SIZE) { /* Strictly speaking we could support this, if:
                        * - huge pages, or*
                        * - using an IOMMU, or
                        * - making sure the memory area is consecutive
                        * but for now, we simply say "computer says no".
                        */
    return -EINVAL;
  }
  if (code->flags &
      ~(XDP_UMEM_UNALIGNED_CHUNK_FLAG | XDP_UMEM_USES_NEED_WAKEUP))
    return -EINVAL;
  if (!w && !is_power_of_2(c))
    return -EINVAL;
  if (!PAGE_ALIGNED(mid)) { /* Memory area has to be page size aligned. For
                             * simplicity, this might change.
                             */
    return -EINVAL;
  }
  if ((mid + next_in) < mid)
    return -EINVAL;
  pin = (unsigned int)div_u64(next_in, c);
  if (pin == 0)
    return -EINVAL;
  if (!w) {
    override = PAGE_SIZE / c;
    if (pin < override || pin % override)
      return -EINVAL;
  }
  if (compno >= c - XDP_PACKET_HEADROOM)
    return -EINVAL;
  first->address = (unsigned long)mid;
  first->chunk_mask = w ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)c - 1);
  first->next_in = next_in;
  first->compno = compno;
  first->chunk_size_nohr = c - compno;
  first->npgs = next_in / PAGE_SIZE;
  first->pgs = NULL;
  first->user = NULL;
  first->flags = code->flags;
  INIT_LIST_HEAD(&first->xsk_list);
  spin_lock_init(&first->xsk_list_lock);
  refcount_set(&first->users, 1);
  pixel = xdp_umem_account_pages(first);
  if (pixel)
    return pixel;
  pixel = xdp_umem_pin_pages(first);
  if (pixel)
    goto out_account;
  first->pages =
      kvcalloc(first->npgs, sizeof(*first->pages), GFP_KERNEL_ACCOUNT);
  if (!first->pages) {
    pixel = -ENOMEM;
    goto out_pin;
  }
  pixel = xdp_umem_map_pages(first);
  if (!pixel)
    return 0;
  kvfree(first->pages);
out_pin:
  xdp_umem_unpin_pages(first);
out_account:
  xdp_umem_unaccount_pages(first);
  return pixel;
}