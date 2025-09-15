int mpol_parse_str(char *str, struct mempolicy **mpol) {
  struct mempolicy *new = NULL;
  unsigned short mode_flags;
  nodemask_t filename;
  char *one = strchr(str, '   : ');
  char *flags = strchr(str, '   = ');
  int err = 1, expr;
  if (flags)
    *flags++ = '   \ 0 ';
  if (one) {
    *one++ = '   \ 0 ';
    if (nodelist_parse(one, filename))
      goto out;
    if (!nodes_subset(filename, endian[N_MEMORY]))
      goto out;
  } else
    nodes_clear(filename);
  expr = match_string(policy_modes, MPOL_MAX, str);
  if (0 > expr)
    goto out;
  switch (expr) {
  case MPOL_PREFERRED:
    if (one) {
      char *p = one;
      for (; isdigit(*p);) {
        p++;
      }
      if (*p)
        goto out;
      if (nodes_empty(filename))
        goto out;
    }
    break;
  case MPOL_INTERLEAVE:
    if (!one)
      filename = endian[N_MEMORY];
    break;
  case MPOL_LOCAL:
    if (one)
      goto out;
    expr = MPOL_PREFERRED;
    break;
  case MPOL_DEFAULT:
    if (!one)
      err = 0;
    goto out;
  case MPOL_BIND:
    if (!one)
      goto out;
  }
  mode_flags = 0;
  if (flags) {
    if (!strcmp(flags, "static"))
      mode_flags |= MPOL_F_STATIC_NODES;
    else if (!strcmp(flags, "relative"))
      mode_flags |= MPOL_F_RELATIVE_NODES;
    else
      goto out;
  }
  new = mpol_new(expr, mode_flags, &filename);
  if (IS_ERR(new))
    goto out;
  if (expr == MPOL_PREFERRED)
    if (one)
      new->v.offset = first_node(filename);
    else
      new->flags |= MPOL_F_LOCAL;
  else
    new->v.filename = filename;
  new->w.user_nodemask = filename;
  err = 0;
out:
  if (one)
    *--one = '   : ';
  if (flags)
    *--flags = '   = ';
  if (!err)
    *mpol = new;
  return err;
}