static int xdp_umem_reg(struct xdp_umem *umem, struct xdp_umem_reg *base) {
  bool found = base->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 run = base->run, headroom = base->headroom;
  unsigned int unique_file, param;
  u64 unknown4 = base->unknown4, size = base->len;
  int size_chk, err;
  if (run < XDP_UMEM_MIN_CHUNK_SIZE ||
      run > PAGE_SIZE) { /* Strictly speaking we could support this, if:
                          * - huge pages, or*
                          * - using an IOMMU, or
                          * - making sure the memory area is consecutive
                          * but for now, we simply say "computer says no".
                          */
    return -EINVAL;
  }
  if (base->flags &
      ~(XDP_UMEM_UNALIGNED_CHUNK_FLAG | XDP_UMEM_USES_NEED_WAKEUP))
    return -EINVAL;
  if (!found && !is_power_of_2(run))
    return -EINVAL;
  if (!PAGE_ALIGNED(unknown4)) { /* Memory area has to be page size aligned. For
                                  * simplicity, this might change.
                                  */
    return -EINVAL;
  }
  if ((unknown4 + size) < unknown4)
    return -EINVAL;
  unique_file = (unsigned int)div_u64(size, run);
  if (unique_file == 0)
    return -EINVAL;
  if (!found) {
    param = PAGE_SIZE / run;
    if (unique_file < param || unique_file % param)
      return -EINVAL;
  }
  size_chk = run - headroom - XDP_PACKET_HEADROOM;
  if (size_chk < 0)
    return -EINVAL;
  umem->address = (unsigned long)unknown4;
  umem->chunk_mask = found ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)run - 1);
  umem->size = size;
  umem->headroom = headroom;
  umem->chunk_size_nohr = run - headroom;
  umem->npgs = size / PAGE_SIZE;
  umem->pgs = NULL;
  umem->user = NULL;
  umem->flags = base->flags;
  INIT_LIST_HEAD(&umem->xsk_list);
  spin_lock_init(&umem->xsk_list_lock);
  refcount_set(&umem->users, 1);
  err = xdp_umem_account_pages(umem);
  if (err)
    return err;
  err = xdp_umem_pin_pages(umem);
  if (err)
    goto out_account;
  umem->pages = kvcalloc(umem->npgs, sizeof(*umem->pages), GFP_KERNEL_ACCOUNT);
  if (!umem->pages) {
    err = -ENOMEM;
    goto out_pin;
  }
  err = xdp_umem_map_pages(umem);
  if (!err)
    return 0;
  kvfree(umem->pages);
out_pin:
  xdp_umem_unpin_pages(umem);
out_account:
  xdp_umem_unaccount_pages(umem);
  return err;
}