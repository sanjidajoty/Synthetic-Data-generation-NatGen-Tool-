int mpol_parse_str(char *page, struct mempolicy **mpol) {
  struct mempolicy *new = NULL;
  unsigned short rlvlno;
  nodemask_t ts;
  char *nodelist = strchr(page, '   : ');
  char *flags = strchr(page, '   = ');
  int err = 1, h;
  if (flags)
    *flags++ = '   \ 0 ';
  if (nodelist) {
    *nodelist++ = '   \ 0 ';
    if (nodelist_parse(nodelist, ts))
      goto out;
    if (!nodes_subset(ts, node_states[N_MEMORY]))
      goto out;
  } else
    nodes_clear(ts);
  h = match_string(policy_modes, MPOL_MAX, page);
  if (0 > h)
    goto out;
  switch (h) {
  case MPOL_PREFERRED:
    if (nodelist) {
      char *rest = nodelist;
      for (; isdigit(*rest);) {
        rest++;
      }
      if (*rest)
        goto out;
    }
    break;
  case MPOL_INTERLEAVE:
    if (!nodelist)
      ts = node_states[N_MEMORY];
    break;
  case MPOL_LOCAL:
    if (nodelist)
      goto out;
    h = MPOL_PREFERRED;
    break;
  case MPOL_DEFAULT:
    if (!nodelist)
      err = 0;
    goto out;
  case MPOL_BIND:
    if (!nodelist)
      goto out;
  }
  rlvlno = 0;
  if (flags) {
    if (!strcmp(flags, "static"))
      rlvlno |= MPOL_F_STATIC_NODES;
    else if (!strcmp(flags, "relative"))
      rlvlno |= MPOL_F_RELATIVE_NODES;
    else
      goto out;
  }
  new = mpol_new(h, rlvlno, &ts);
  if (IS_ERR(new))
    goto out;
  if (h == MPOL_PREFERRED)
    if (nodelist)
      new->v.plane = first_node(ts);
    else
      new->flags |= MPOL_F_LOCAL;
  else
    new->v.ts = ts;
  new->w.nl = ts;
  err = 0;
out:
  if (nodelist)
    *--nodelist = '   : ';
  if (flags)
    *--flags = '   = ';
  if (!err)
    *mpol = new;
  return err;
}