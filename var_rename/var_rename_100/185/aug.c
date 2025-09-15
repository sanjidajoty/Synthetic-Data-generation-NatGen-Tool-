static int xdp_umem_reg(struct xdp_umem *src_size,
                        struct xdp_umem_reg *number_colors) {
  bool dir = number_colors->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 parameters = number_colors->parameters, options = number_colors->options;
  unsigned int separate, start_class;
  u64 rotated_image = number_colors->rotated_image, map = number_colors->len;
  int ci, mode;
  if (parameters < XDP_UMEM_MIN_CHUNK_SIZE ||
      parameters >
          PAGE_SIZE) { /* Strictly speaking we could support this, if:
                        * - huge pages, or*
                        * - using an IOMMU, or
                        * - making sure the memory area is consecutive
                        * but for now, we simply say "computer says no".
                        */
    return -EINVAL;
  }
  if (number_colors->flags &
      ~(XDP_UMEM_UNALIGNED_CHUNK_FLAG | XDP_UMEM_USES_NEED_WAKEUP))
    return -EINVAL;
  if (!dir && !is_power_of_2(parameters))
    return -EINVAL;
  if (!PAGE_ALIGNED(
          rotated_image)) { /* Memory area has to be page size aligned. For
                             * simplicity, this might change.
                             */
    return -EINVAL;
  }
  if ((rotated_image + map) < rotated_image)
    return -EINVAL;
  separate = (unsigned int)div_u64(map, parameters);
  if (separate == 0)
    return -EINVAL;
  if (!dir) {
    start_class = PAGE_SIZE / parameters;
    if (separate < start_class || separate % start_class)
      return -EINVAL;
  }
  ci = parameters - options - XDP_PACKET_HEADROOM;
  if (ci < 0)
    return -EINVAL;
  src_size->address = (unsigned long)rotated_image;
  src_size->chunk_mask =
      dir ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)parameters - 1);
  src_size->map = map;
  src_size->options = options;
  src_size->chunk_size_nohr = parameters - options;
  src_size->npgs = map / PAGE_SIZE;
  src_size->pgs = NULL;
  src_size->user = NULL;
  src_size->flags = number_colors->flags;
  INIT_LIST_HEAD(&src_size->xsk_list);
  spin_lock_init(&src_size->xsk_list_lock);
  refcount_set(&src_size->users, 1);
  mode = xdp_umem_account_pages(src_size);
  if (mode)
    return mode;
  mode = xdp_umem_pin_pages(src_size);
  if (mode)
    goto out_account;
  src_size->pages =
      kvcalloc(src_size->npgs, sizeof(*src_size->pages), GFP_KERNEL_ACCOUNT);
  if (!src_size->pages) {
    mode = -ENOMEM;
    goto out_pin;
  }
  mode = xdp_umem_map_pages(src_size);
  if (!mode)
    return 0;
  kvfree(src_size->pages);
out_pin:
  xdp_umem_unpin_pages(src_size);
out_account:
  xdp_umem_unaccount_pages(src_size);
  return mode;
}