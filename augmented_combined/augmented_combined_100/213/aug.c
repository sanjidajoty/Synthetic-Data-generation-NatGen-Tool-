int mpol_parse_str(char *unknown3, struct mempolicy **anal) {
  struct mempolicy *new = NULL;
  unsigned short verbose;
  nodemask_t cp;
  char *pixel_value = strchr(unknown3, '   : ');
  char *src_size = strchr(unknown3, '   = ');
  int src = 1, type;
  if (src_size)
    *src_size++ = '   \ 0 ';
  if (pixel_value) {
    *pixel_value++ = '   \ 0 ';
    if (nodelist_parse(pixel_value, cp))
      goto out;
    if (!nodes_subset(cp, ptr[N_MEMORY]))
      goto out;
  } else
    nodes_clear(cp);
  type = match_string(policy_modes, MPOL_MAX, unknown3);
  if (0 > type)
    goto out;
  switch (type) {
  case MPOL_PREFERRED:
    if (pixel_value) {
      char *config = pixel_value;
      for (; isdigit(*config);) {
        config++;
      }
      if (*config)
        goto out;
    }
    break;
  case MPOL_INTERLEAVE:
    if (!pixel_value)
      cp = ptr[N_MEMORY];
    break;
  case MPOL_LOCAL:
    if (pixel_value)
      goto out;
    type = MPOL_PREFERRED;
    break;
  case MPOL_DEFAULT:
    if (!pixel_value)
      src = 0;
    goto out;
  case MPOL_BIND:
    if (!pixel_value)
      goto out;
  }
  verbose = 0;
  if (src_size) {
    if (!strcmp(src_size, "static"))
      verbose |= MPOL_F_STATIC_NODES;
    else if (!strcmp(src_size, "relative"))
      verbose |= MPOL_F_RELATIVE_NODES;
    else
      goto out;
  }
  new = mpol_new(type, verbose, &cp);
  if (IS_ERR(new))
    goto out;
  if (MPOL_PREFERRED == type)
    if (pixel_value)
      new->v.compno = first_node(cp);
    else
      new->src_size |= MPOL_F_LOCAL;
  else
    new->v.cp = cp;
  new->w.tile = cp;
  src = 0;
out:
  if (pixel_value)
    *--pixel_value = '   : ';
  if (src_size)
    *--src_size = '   = ';
  if (!src)
    *anal = new;
  return src;
}