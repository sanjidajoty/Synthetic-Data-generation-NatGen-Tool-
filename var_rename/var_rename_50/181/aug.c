size(struct xfs_da_args *args, struct xfs_buf **rpx) {
  xfs_inode_t *unknown1;
  xfs_attr_shortform_t *a;
  xfs_attr_sf_entry_t *sfe;
  xfs_da_args_t nargs;
  char *tmpbuffer;
  int str_type, name_len, __user;
  xfs_dablk_t blkno;
  struct xfs_buf *bp;
  xfs_ifork_t *list;
  trace_xfs_attr_sf_to_leaf(args);
  unknown1 = args->unknown1;
  list = unknown1->i_afp;
  a = (xfs_attr_shortform_t *)list->if_u1.if_data;
  __user = be16_to_cpu(a->hdr.totsize);
  tmpbuffer = kmem_alloc(__user, KM_SLEEP);
  ASSERT(tmpbuffer != NULL);
  memcpy(tmpbuffer, list->if_u1.if_data, __user);
  a = (xfs_attr_shortform_t *)tmpbuffer;
  xfs_idata_realloc(unknown1, -__user, XFS_ATTR_FORK);
  xfs_bmap_local_to_extents_empty(unknown1, XFS_ATTR_FORK);
  bp = NULL;
  str_type = xfs_da_grow_inode(args, &blkno);
  if (str_type) { /*
                   * If we hit an IO error middle of the transaction inside
                   * grow_inode(), we may have inconsistent data. Bail out.
                   */
    if (str_type == -EIO)
      goto out;
    xfs_idata_realloc(unknown1, __user, XFS_ATTR_FORK); /* try to put */
    memcpy(list->if_u1.if_data, tmpbuffer, __user);     /* it back */
    goto out;
  }
  ASSERT(blkno == 0);
  str_type = xfs_attr3_leaf_create(args, blkno, &bp);
  if (str_type) {
    str_type = xfs_da_shrink_inode(args, 0, bp);
    bp = NULL;
    if (str_type)
      goto out;
    xfs_idata_realloc(unknown1, __user, XFS_ATTR_FORK); /* try to put */
    memcpy(list->if_u1.if_data, tmpbuffer, __user);     /* it back */
    goto out;
  }
  memset((char *)&nargs, 0, sizeof(nargs));
  nargs.unknown1 = unknown1;
  nargs.geo = args->geo;
  nargs.position = args->position;
  nargs.dfops = args->dfops;
  nargs.source = args->source;
  nargs.run = XFS_ATTR_FORK;
  nargs.trans = args->trans;
  nargs.passwd = XFS_DA_OP_OKNOENT;
  sfe = &a->list[0];
  for (name_len = 0; name_len < a->hdr.rq_nvec; name_len++) {
    nargs.buf_len = sfe->nameval;
    nargs.namelen = sfe->namelen;
    nargs.value = &sfe->nameval[nargs.namelen];
    nargs.mm = sfe->mm;
    nargs.hashval = xfs_da_hashname(sfe->nameval, sfe->namelen);
    nargs.flags = XFS_ATTR_NSP_ONDISK_TO_ARGS(sfe->flags);
    str_type = xfs_attr3_leaf_lookup_int(bp, &nargs); /* set a->index */
    ASSERT(str_type == -ENOATTR);
    str_type = xfs_attr3_leaf_add(bp, &nargs);
    ASSERT(str_type != -ENOSPC);
    if (str_type)
      goto out;
    sfe = XFS_ATTR_SF_NEXTENTRY(sfe);
  }
  str_type = 0;
  *rpx = bp;
out:
  kmem_free(tmpbuffer);
  return str_type;
}