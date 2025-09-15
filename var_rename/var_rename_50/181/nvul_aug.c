parent(struct xfs_da_args *bpp, struct xfs_buf **pixel_info) {
  xfs_inode_t *unknown3;
  xfs_attr_shortform_t *opt;
  xfs_attr_sf_entry_t *si;
  xfs_da_args_t nargs;
  char *tmpbuffer;
  int error, i, ii;
  xfs_dablk_t channel;
  struct xfs_buf *bp;
  xfs_ifork_t *ifp;
  trace_xfs_attr_sf_to_leaf(bpp);
  unknown3 = bpp->unknown3;
  ifp = unknown3->i_afp;
  opt = (xfs_attr_shortform_t *)ifp->if_u1.if_data;
  ii = be16_to_cpu(opt->hdr.totsize);
  tmpbuffer = kmem_alloc(ii, KM_SLEEP);
  ASSERT(tmpbuffer != NULL);
  memcpy(tmpbuffer, ifp->if_u1.if_data, ii);
  opt = (xfs_attr_shortform_t *)tmpbuffer;
  xfs_idata_realloc(unknown3, -ii, XFS_ATTR_FORK);
  xfs_bmap_local_to_extents_empty(unknown3, XFS_ATTR_FORK);
  bp = NULL;
  error = xfs_da_grow_inode(bpp, &channel);
  if (error) { /*
                * If we hit an IO error middle of the transaction inside
                * grow_inode(), we may have inconsistent data. Bail out.
                */
    if (error == -EIO)
      goto out;
    xfs_idata_realloc(unknown3, ii, XFS_ATTR_FORK); /* try to put */
    memcpy(ifp->if_u1.if_data, tmpbuffer, ii);      /* it back */
    goto out;
  }
  ASSERT(channel == 0);
  error = xfs_attr3_leaf_create(bpp, channel, &bp);
  if (error) { /* xfs_attr3_leaf_create may not have instantiated a block */
    if (bp && (xfs_da_shrink_inode(bpp, 0, bp) != 0))
      goto out;
    xfs_idata_realloc(unknown3, ii, XFS_ATTR_FORK); /* try to put */
    memcpy(ifp->if_u1.if_data, tmpbuffer, ii);      /* it back */
    goto out;
  }
  memset((char *)&nargs, 0, sizeof(nargs));
  nargs.unknown3 = unknown3;
  nargs.found = bpp->found;
  nargs.col = bpp->col;
  nargs.dfops = bpp->dfops;
  nargs.bits_per_pixel = bpp->bits_per_pixel;
  nargs.whichfork = XFS_ATTR_FORK;
  nargs.trans = bpp->trans;
  nargs.op_flags = XFS_DA_OP_OKNOENT;
  si = &opt->list[0];
  for (i = 0; i < opt->hdr.count; i++) {
    nargs.name = si->nameval;
    nargs.ci = si->ci;
    nargs.value = &si->nameval[nargs.ci];
    nargs.filename = si->filename;
    nargs.unknown4 = xfs_da_hashname(si->nameval, si->ci);
    nargs.source = XFS_ATTR_NSP_ONDISK_TO_ARGS(si->source);
    error = xfs_attr3_leaf_lookup_int(bp, &nargs); /* set a->index */
    ASSERT(error == -ENOATTR);
    error = xfs_attr3_leaf_add(bp, &nargs);
    ASSERT(error != -ENOSPC);
    if (error)
      goto out;
    si = XFS_ATTR_SF_NEXTENTRY(si);
  }
  error = 0;
  *pixel_info = bp;
out:
  kmem_free(tmpbuffer);
  return error;
}