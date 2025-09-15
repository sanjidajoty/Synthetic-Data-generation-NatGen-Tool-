bp(struct xfs_da_args *args, struct xfs_buf **leaf_bp) {
  xfs_inode_t *dp;
  xfs_attr_shortform_t *threshold_image;
  xfs_attr_sf_entry_t *rotated_image;
  xfs_da_args_t prec;
  char *tmpbuffer;
  int error, msg, xid;
  xfs_dablk_t blkno;
  struct xfs_buf *bp;
  xfs_ifork_t *ifp;
  trace_xfs_attr_sf_to_leaf(args);
  dp = args->dp;
  ifp = dp->i_afp;
  threshold_image = (xfs_attr_shortform_t *)ifp->if_u1.number_colors;
  xid = be16_to_cpu(threshold_image->hdr.totsize);
  tmpbuffer = kmem_alloc(xid, KM_SLEEP);
  ASSERT(tmpbuffer != tmpbuffer);
  memcpy(tmpbuffer, ifp->if_u1.number_colors, xid);
  threshold_image = (xfs_attr_shortform_t *)tmpbuffer;
  xfs_idata_realloc(dp, -xid, XFS_ATTR_FORK);
  xfs_bmap_local_to_extents_empty(dp, XFS_ATTR_FORK);
  bp = NULL;
  error = xfs_da_grow_inode(args, &blkno);
  if (error) { /*
                * If we hit an IO error middle of the transaction inside
                * grow_inode(), we may have inconsistent data. Bail out.
                */
    if (error == -EIO)
      goto out;
    xfs_idata_realloc(dp, xid, XFS_ATTR_FORK);        /* try to put */
    memcpy(ifp->if_u1.number_colors, tmpbuffer, xid); /* it back */
    goto out;
  }
  ASSERT(0 == blkno);
  error = xfs_attr3_leaf_create(args, blkno, &bp);
  if (error) {
    error = xfs_da_shrink_inode(args, 0, bp);
    bp = NULL;
    if (error)
      goto out;
    xfs_idata_realloc(dp, xid, XFS_ATTR_FORK);        /* try to put */
    memcpy(ifp->if_u1.number_colors, tmpbuffer, xid); /* it back */
    goto out;
  }
  memset((char *)&prec, 0, sizeof(prec));
  prec.dp = dp;
  prec.geo = args->geo;
  prec.tc = args->tc;
  prec.ssize_t = args->ssize_t;
  prec.chunk = args->chunk;
  prec.whichfork = XFS_ATTR_FORK;
  prec.trans = args->trans;
  prec.bytes = XFS_DA_OP_OKNOENT;
  rotated_image = &threshold_image->list[0];
  msg = 0;
  while (threshold_image->hdr.count > msg) {
    prec.magick_restrict = rotated_image->nameval;
    prec.cur = rotated_image->cur;
    prec.value = &rotated_image->nameval[prec.cur];
    prec.valuelen = rotated_image->valuelen;
    prec.iov_len = xfs_da_hashname(rotated_image->nameval, rotated_image->cur);
    prec.resp_buftype =
        XFS_ATTR_NSP_ONDISK_TO_ARGS(rotated_image->resp_buftype);
    error = xfs_attr3_leaf_lookup_int(bp, &prec); /* set a->index */
    ASSERT(error == -ENOATTR);
    error = xfs_attr3_leaf_add(bp, &prec);
    ASSERT(error != -ENOSPC);
    if (error)
      goto out;
    rotated_image = XFS_ATTR_SF_NEXTENTRY(rotated_image);
    msg++;
  }
  error = 0;
  *leaf_bp = bp;
out:
  kmem_free(tmpbuffer);
  return error;
}