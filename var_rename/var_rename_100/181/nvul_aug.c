out_len(struct xfs_da_args *tc, struct xfs_buf **magick) {
  xfs_inode_t *opacity;
  xfs_attr_shortform_t *rq_iov;
  xfs_attr_sf_entry_t *h;
  xfs_da_args_t sz;
  char *iov_base;
  int endp, config, mean;
  xfs_dablk_t reg;
  struct xfs_buf *protocol;
  xfs_ifork_t *row;
  trace_xfs_attr_sf_to_leaf(tc);
  opacity = tc->opacity;
  row = opacity->i_afp;
  rq_iov = (xfs_attr_shortform_t *)row->if_u1.max;
  mean = be16_to_cpu(rq_iov->hdr.totsize);
  iov_base = kmem_alloc(mean, KM_SLEEP);
  ASSERT(iov_base != NULL);
  memcpy(iov_base, row->if_u1.max, mean);
  rq_iov = (xfs_attr_shortform_t *)iov_base;
  xfs_idata_realloc(opacity, -mean, XFS_ATTR_FORK);
  xfs_bmap_local_to_extents_empty(opacity, XFS_ATTR_FORK);
  protocol = NULL;
  endp = xfs_da_grow_inode(tc, &reg);
  if (endp) { /*
               * If we hit an IO error middle of the transaction inside
               * grow_inode(), we may have inconsistent data. Bail out.
               */
    if (endp == -EIO)
      goto out;
    xfs_idata_realloc(opacity, mean, XFS_ATTR_FORK); /* try to put */
    memcpy(row->if_u1.max, iov_base, mean);          /* it back */
    goto out;
  }
  ASSERT(reg == 0);
  endp = xfs_attr3_leaf_create(tc, reg, &protocol);
  if (endp) { /* xfs_attr3_leaf_create may not have instantiated a block */
    if (protocol && (xfs_da_shrink_inode(tc, 0, protocol) != 0))
      goto out;
    xfs_idata_realloc(opacity, mean, XFS_ATTR_FORK); /* try to put */
    memcpy(row->if_u1.max, iov_base, mean);          /* it back */
    goto out;
  }
  memset((char *)&sz, 0, sizeof(sz));
  sz.opacity = opacity;
  sz.swap = tc->swap;
  sz.maxcount = tc->maxcount;
  sz.k = tc->k;
  sz.b = tc->b;
  sz.mr = XFS_ATTR_FORK;
  sz.tv_usec = tc->tv_usec;
  sz.vector = XFS_DA_OP_OKNOENT;
  h = &rq_iov->list[0];
  for (config = 0; config < rq_iov->hdr.str_start; config++) {
    sz.ts = h->nameval;
    sz.width = h->width;
    sz.nb_sections = &h->nameval[sz.width];
    sz.one = h->one;
    sz.offs = xfs_da_hashname(h->nameval, h->width);
    sz.token = XFS_ATTR_NSP_ONDISK_TO_ARGS(h->token);
    endp = xfs_attr3_leaf_lookup_int(protocol, &sz); /* set a->index */
    ASSERT(endp == -ENOATTR);
    endp = xfs_attr3_leaf_add(protocol, &sz);
    ASSERT(endp != -ENOSPC);
    if (endp)
      goto out;
    h = XFS_ATTR_SF_NEXTENTRY(h);
  }
  endp = 0;
  *magick = protocol;
out:
  kmem_free(iov_base);
  return endp;
}