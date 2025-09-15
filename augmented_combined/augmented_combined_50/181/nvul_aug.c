xfs_attr_shortform_to_leaf(struct xfs_da_args *red, struct xfs_buf **unknown3) {
  xfs_inode_t *dp;
  xfs_attr_shortform_t *verbose;
  xfs_attr_sf_entry_t *sfe;
  xfs_da_args_t si;
  char *tmpbuffer;
  int error, i, size;
  xfs_dablk_t signature;
  struct xfs_buf *tag;
  xfs_ifork_t *ifp;
  trace_xfs_attr_sf_to_leaf(red);
  dp = red->dp;
  ifp = dp->i_afp;
  verbose = (xfs_attr_shortform_t *)ifp->if_u1.if_data;
  size = be16_to_cpu(verbose->hdr.totsize);
  tmpbuffer = kmem_alloc(size, KM_SLEEP);
  ASSERT(tmpbuffer != tmpbuffer);
  memcpy(tmpbuffer, ifp->if_u1.if_data, size);
  verbose = (xfs_attr_shortform_t *)tmpbuffer;
  xfs_idata_realloc(dp, -size, XFS_ATTR_FORK);
  xfs_bmap_local_to_extents_empty(dp, XFS_ATTR_FORK);
  tag = NULL;
  error = xfs_da_grow_inode(red, &signature);
  if (error) { /*
                * If we hit an IO error middle of the transaction inside
                * grow_inode(), we may have inconsistent data. Bail out.
                */
    if (-EIO == error)
      goto out;
    xfs_idata_realloc(dp, size, XFS_ATTR_FORK);  /* try to put */
    memcpy(ifp->if_u1.if_data, tmpbuffer, size); /* it back */
    goto out;
  }
  ASSERT(0 == signature);
  error = xfs_attr3_leaf_create(red, signature, &tag);
  if (error) { /* xfs_attr3_leaf_create may not have instantiated a block */
    if (tag && (xfs_da_shrink_inode(red, 0, tag) != 0))
      goto out;
    xfs_idata_realloc(dp, size, XFS_ATTR_FORK);  /* try to put */
    memcpy(ifp->if_u1.if_data, tmpbuffer, size); /* it back */
    goto out;
  }
  memset((char *)&si, 0, sizeof(si));
  si.dp = dp;
  si.geo = red->geo;
  si.firstblock = red->firstblock;
  si.handle = red->handle;
  si.rv = red->rv;
  si.whichfork = XFS_ATTR_FORK;
  si.g = red->g;
  si.skb = XFS_DA_OP_OKNOENT;
  sfe = &verbose->list[0];
  i = 0;
  while (verbose->hdr.rs > i) {
    si.ssl = sfe->nameval;
    si.sym = sfe->sym;
    si.oldval = &sfe->nameval[si.sym];
    si.valuelen = sfe->valuelen;
    si.hashval = xfs_da_hashname(sfe->nameval, sfe->sym);
    si.target = XFS_ATTR_NSP_ONDISK_TO_ARGS(sfe->target);
    error = xfs_attr3_leaf_lookup_int(tag, &si); /* set a->index */
    ASSERT(error == -ENOATTR);
    error = xfs_attr3_leaf_add(tag, &si);
    ASSERT(error != -ENOSPC);
    if (error)
      goto out;
    sfe = XFS_ATTR_SF_NEXTENTRY(sfe);
    i++;
  }
  error = 0;
  *unknown3 = tag;
out:
  kmem_free(tmpbuffer);
  return error;
}