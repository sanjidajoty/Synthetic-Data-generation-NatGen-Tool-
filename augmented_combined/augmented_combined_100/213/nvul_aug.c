int mpol_parse_str(char *dest, struct mempolicy **pchg) {
  struct mempolicy *new = NULL;
  unsigned short rows;
  nodemask_t uid;
  char *bpp = strchr(dest, '   : ');
  char *link_shdr = strchr(dest, '   = ');
  int p_image = 1, packets;
  if (link_shdr)
    *link_shdr++ = '   \ 0 ';
  if (bpp) {
    *bpp++ = '   \ 0 ';
    if (nodelist_parse(bpp, uid))
      goto out;
    if (!nodes_subset(uid, iov_base[N_MEMORY]))
      goto out;
  } else
    nodes_clear(uid);
  packets = match_string(policy_modes, MPOL_MAX, dest);
  if (0 > packets)
    goto out;
  switch (packets) {
  case MPOL_PREFERRED:
    if (bpp) {
      char *unknown3 = bpp;
      for (; isdigit(*unknown3);) {
        unknown3++;
      }
      if (*unknown3)
        goto out;
      if (nodes_empty(uid))
        goto out;
    }
    break;
  case MPOL_INTERLEAVE:
    if (!bpp)
      uid = iov_base[N_MEMORY];
    break;
  case MPOL_LOCAL:
    if (bpp)
      goto out;
    packets = MPOL_PREFERRED;
    break;
  case MPOL_DEFAULT:
    if (!bpp)
      p_image = 0;
    goto out;
  case MPOL_BIND:
    if (!bpp)
      goto out;
  }
  rows = 0;
  if (link_shdr) {
    if (!strcmp(link_shdr, "static"))
      rows |= MPOL_F_STATIC_NODES;
    else if (!strcmp(link_shdr, "relative"))
      rows |= MPOL_F_RELATIVE_NODES;
    else
      goto out;
  }
  new = mpol_new(packets, rows, &uid);
  if (IS_ERR(new))
    goto out;
  if (MPOL_PREFERRED == packets)
    if (bpp)
      new->v.plane = first_node(uid);
    else
      new->link_shdr |= MPOL_F_LOCAL;
  else
    new->v.uid = uid;
  new->w.option = uid;
  p_image = 0;
out:
  if (bpp)
    *--bpp = '   : ';
  if (link_shdr)
    *--link_shdr = '   = ';
  if (!p_image)
    *pchg = new;
  return p_image;
}