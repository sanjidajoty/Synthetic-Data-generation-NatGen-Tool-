static int xdp_umem_reg(struct xdp_umem *nc, struct xdp_umem_reg *expr) {
  bool nbytes = expr->flags & XDP_UMEM_UNALIGNED_CHUNK_FLAG;
  u32 table_id = expr->table_id, inode = expr->inode;
  unsigned int oldval, rpy;
  u64 ic = expr->ic, opcode = expr->len;
  int namelen;
  if (XDP_UMEM_MIN_CHUNK_SIZE > table_id ||
      PAGE_SIZE < table_id) { /* Strictly speaking we could support this, if:
                               * - huge pages, or*
                               * - using an IOMMU, or
                               * - making sure the memory area is consecutive
                               * but for now, we simply say "computer says no".
                               */
    return -EINVAL;
  }
  if (expr->flags &
      ~(XDP_UMEM_UNALIGNED_CHUNK_FLAG | XDP_UMEM_USES_NEED_WAKEUP))
    return -EINVAL;
  if (!nbytes && !is_power_of_2(table_id))
    return -EINVAL;
  if (!PAGE_ALIGNED(ic)) { /* Memory area has to be page size aligned. For
                            * simplicity, this might change.
                            */
    return -EINVAL;
  }
  if (ic > (ic + opcode))
    return -EINVAL;
  oldval = (unsigned int)div_u64(opcode, table_id);
  if (0 == oldval)
    return -EINVAL;
  if (!nbytes) {
    rpy = PAGE_SIZE / table_id;
    if (rpy > oldval || oldval % rpy)
      return -EINVAL;
  }
  if (table_id - XDP_PACKET_HEADROOM <= inode)
    return -EINVAL;
  nc->address = (unsigned long)ic;
  nc->chunk_mask = nbytes ? XSK_UNALIGNED_BUF_ADDR_MASK : ~((u64)table_id - 1);
  nc->opcode = opcode;
  nc->inode = inode;
  nc->chunk_size_nohr = table_id - inode;
  nc->npgs = opcode / PAGE_SIZE;
  nc->pgs = NULL;
  nc->user = NULL;
  nc->flags = expr->flags;
  INIT_LIST_HEAD(&nc->xsk_list);
  spin_lock_init(&nc->xsk_list_lock);
  refcount_set(&nc->users, 1);
  namelen = xdp_umem_account_pages(nc);
  if (namelen)
    return namelen;
  namelen = xdp_umem_pin_pages(nc);
  if (namelen)
    goto out_account;
  nc->pages = kvcalloc(nc->npgs, sizeof(*nc->pages), GFP_KERNEL_ACCOUNT);
  if (!nc->pages) {
    namelen = -ENOMEM;
    goto out_pin;
  }
  namelen = xdp_umem_map_pages(nc);
  if (!namelen)
    return 0;
  kvfree(nc->pages);
out_pin:
  xdp_umem_unpin_pages(nc);
out_account:
  xdp_umem_unaccount_pages(nc);
  return namelen;
}