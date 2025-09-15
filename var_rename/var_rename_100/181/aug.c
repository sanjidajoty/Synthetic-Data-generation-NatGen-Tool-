size_t(struct xfs_da_args *rec, struct xfs_buf **base) {
  xfs_inode_t *st;
  xfs_attr_shortform_t *next_out;
  xfs_attr_sf_entry_t *resno;
  xfs_da_args_t planes;
  char *host_call;
  int threshold_view, sa, range;
  xfs_dablk_t packet;
  struct xfs_buf *stack;
  xfs_ifork_t *ses;
  trace_xfs_attr_sf_to_leaf(rec);
  st = rec->st;
  ses = st->i_afp;
  next_out = (xfs_attr_shortform_t *)ses->if_u1.j;
  range = be16_to_cpu(next_out->hdr.totsize);
  host_call = kmem_alloc(range, KM_SLEEP);
  ASSERT(host_call != NULL);
  memcpy(host_call, ses->if_u1.j, range);
  next_out = (xfs_attr_shortform_t *)host_call;
  xfs_idata_realloc(st, -range, XFS_ATTR_FORK);
  xfs_bmap_local_to_extents_empty(st, XFS_ATTR_FORK);
  stack = NULL;
  threshold_view = xfs_da_grow_inode(rec, &packet);
  if (threshold_view) { /*
                         * If we hit an IO error middle of the transaction
                         * inside grow_inode(), we may have inconsistent data.
                         * Bail out.
                         */
    if (threshold_view == -EIO)
      goto out;
    xfs_idata_realloc(st, range, XFS_ATTR_FORK); /* try to put */
    memcpy(ses->if_u1.j, host_call, range);      /* it back */
    goto out;
  }
  ASSERT(packet == 0);
  threshold_view = xfs_attr3_leaf_create(rec, packet, &stack);
  if (threshold_view) {
    threshold_view = xfs_da_shrink_inode(rec, 0, stack);
    stack = NULL;
    if (threshold_view)
      goto out;
    xfs_idata_realloc(st, range, XFS_ATTR_FORK); /* try to put */
    memcpy(ses->if_u1.j, host_call, range);      /* it back */
    goto out;
  }
  memset((char *)&planes, 0, sizeof(planes));
  planes.st = st;
  planes.sdb_verdef = rec->sdb_verdef;
  planes.buf_size = rec->buf_size;
  planes.seg = rec->seg;
  planes.unknown5 = rec->unknown5;
  planes.path = XFS_ATTR_FORK;
  planes.iov = rec->iov;
  planes.y = XFS_DA_OP_OKNOENT;
  resno = &next_out->list[0];
  for (sa = 0; sa < next_out->hdr.s_len; sa++) {
    planes.dir = resno->nameval;
    planes.b = resno->b;
    planes.param = &resno->nameval[planes.b];
    planes.oldval = resno->oldval;
    planes.format = xfs_da_hashname(resno->nameval, resno->b);
    planes.sequence = XFS_ATTR_NSP_ONDISK_TO_ARGS(resno->sequence);
    threshold_view =
        xfs_attr3_leaf_lookup_int(stack, &planes); /* set a->index */
    ASSERT(threshold_view == -ENOATTR);
    threshold_view = xfs_attr3_leaf_add(stack, &planes);
    ASSERT(threshold_view != -ENOSPC);
    if (threshold_view)
      goto out;
    resno = XFS_ATTR_SF_NEXTENTRY(resno);
  }
  threshold_view = 0;
  *base = stack;
out:
  kmem_free(host_call);
  return threshold_view;
}