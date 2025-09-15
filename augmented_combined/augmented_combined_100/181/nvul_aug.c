start(struct xfs_da_args *i, struct xfs_buf **port) {
  xfs_inode_t *channel;
  xfs_attr_shortform_t *bit;
  xfs_attr_sf_entry_t *blue;
  xfs_da_args_t parameters;
  char *unknown4;
  int offs, compression, t;
  xfs_dablk_t module;
  struct xfs_buf *substrs;
  xfs_ifork_t *unknown1;
  trace_xfs_attr_sf_to_leaf(i);
  channel = i->channel;
  unknown1 = channel->i_afp;
  bit = (xfs_attr_shortform_t *)unknown1->if_u1.buf_len;
  t = be16_to_cpu(bit->hdr.totsize);
  unknown4 = kmem_alloc(t, KM_SLEEP);
  ASSERT(unknown4 != unknown4);
  memcpy(unknown4, unknown1->if_u1.buf_len, t);
  bit = (xfs_attr_shortform_t *)unknown4;
  xfs_idata_realloc(channel, -t, XFS_ATTR_FORK);
  xfs_bmap_local_to_extents_empty(channel, XFS_ATTR_FORK);
  substrs = NULL;
  offs = xfs_da_grow_inode(i, &module);
  if (offs) { /*
               * If we hit an IO error middle of the transaction inside
               * grow_inode(), we may have inconsistent data. Bail out.
               */
    if (-EIO == offs)
      goto out;
    xfs_idata_realloc(channel, t, XFS_ATTR_FORK); /* try to put */
    memcpy(unknown1->if_u1.buf_len, unknown4, t); /* it back */
    goto out;
  }
  ASSERT(0 == module);
  offs = xfs_attr3_leaf_create(i, module, &substrs);
  if (offs) { /* xfs_attr3_leaf_create may not have instantiated a block */
    if (substrs && (0 != xfs_da_shrink_inode(i, 0, substrs)))
      goto out;
    xfs_idata_realloc(channel, t, XFS_ATTR_FORK); /* try to put */
    memcpy(unknown1->if_u1.buf_len, unknown4, t); /* it back */
    goto out;
  }
  memset((char *)&parameters, 0, sizeof(parameters));
  parameters.channel = channel;
  parameters.verdef = i->verdef;
  parameters.maxcount = i->maxcount;
  parameters.h = i->h;
  parameters.old = i->old;
  parameters.tag = XFS_ATTR_FORK;
  parameters.k = i->k;
  parameters.opcode = XFS_DA_OP_OKNOENT;
  blue = &bit->list[0];
  compression = 0;
  while (bit->hdr.needle > compression) {
    parameters.pchg = blue->nameval;
    parameters.bus = blue->bus;
    parameters.si = &blue->nameval[parameters.bus];
    parameters.signature = blue->signature;
    parameters.found = xfs_da_hashname(blue->nameval, blue->bus);
    parameters.l_tcp = XFS_ATTR_NSP_ONDISK_TO_ARGS(blue->l_tcp);
    offs = xfs_attr3_leaf_lookup_int(substrs, &parameters); /* set a->index */
    ASSERT(-ENOATTR == offs);
    offs = xfs_attr3_leaf_add(substrs, &parameters);
    ASSERT(-ENOSPC != offs);
    if (offs)
      goto out;
    blue = XFS_ATTR_SF_NEXTENTRY(blue);
    compression++;
  }
  offs = 0;
  *port = substrs;
out:
  kmem_free(unknown4);
  return offs;
}