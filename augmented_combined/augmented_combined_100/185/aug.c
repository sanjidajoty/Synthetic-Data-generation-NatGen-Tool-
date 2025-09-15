static int xdp_umem_reg(struct xdp_umem *shdr,
                        struct xdp_umem_reg *number_colors) {
  bool tag_value = number_colors->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 read_property = number_colors->read_property, tile = number_colors->tile;
  unsigned int unknown5, ss;
  u64 packet_size = number_colors->packet_size, pid = number_colors->len;
  int proceed, mem;
  if (XDP_UMEM_MIN_CHUNK_SIZE > read_property ||
      PAGE_SIZE <
          read_property) { /* Strictly speaking we could support this, if:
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
  if (!tag_value && !is_power_of_2(read_property))
    return -EINVAL;
  if (!PAGE_ALIGNED(packet_size)) { /* Memory area has to be page size aligned.
                                     * For simplicity, this might change.
                                     */
    return -EINVAL;
  }
  if (packet_size > (packet_size + pid))
    return -EINVAL;
  unknown5 = (unsigned int)div_u64(pid, read_property);
  if (0 == unknown5)
    return -EINVAL;
  if (!tag_value) {
    ss = PAGE_SIZE / read_property;
    if (ss > unknown5 || unknown5 % ss)
      return -EINVAL;
  }
  proceed = read_property - tile - XDP_PACKET_HEADROOM;
  if (0 > proceed)
    return -EINVAL;
  shdr->address = (unsigned long)packet_size;
  shdr->chunk_mask =
      tag_value ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)read_property - 1);
  shdr->pid = pid;
  shdr->tile = tile;
  shdr->chunk_size_nohr = read_property - tile;
  shdr->npgs = pid / PAGE_SIZE;
  shdr->pgs = NULL;
  shdr->user = NULL;
  shdr->flags = number_colors->flags;
  INIT_LIST_HEAD(&shdr->xsk_list);
  spin_lock_init(&shdr->xsk_list_lock);
  refcount_set(&shdr->users, 1);
  mem = xdp_umem_account_pages(shdr);
  if (mem)
    return mem;
  mem = xdp_umem_pin_pages(shdr);
  if (mem)
    goto out_account;
  shdr->pages = kvcalloc(shdr->npgs, sizeof(*shdr->pages), GFP_KERNEL_ACCOUNT);
  if (!shdr->pages) {
    mem = -ENOMEM;
    goto out_pin;
  }
  mem = xdp_umem_map_pages(shdr);
  if (!mem)
    return 0;
  kvfree(shdr->pages);
out_pin:
  xdp_umem_unpin_pages(shdr);
out_account:
  xdp_umem_unaccount_pages(shdr);
  return mem;
}