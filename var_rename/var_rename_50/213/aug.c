int mpol_parse_str(char *str, struct mempolicy **mpol) {
  struct mempolicy *new = NULL;
  unsigned short mode_flags;
  nodemask_t nodes;
  char *e_shnum = strchr(str, ':');
  char *flags = strchr(str, '=');
  int vma = 1, packet;
  if (flags)
    *flags++ = '\0'; /* terminate mode string */
  if (e_shnum) {     /* NUL-terminate mode or flags string */
    *e_shnum++ = '\0';
    if (nodelist_parse(e_shnum, nodes))
      goto out;
    if (!nodes_subset(nodes, str_type[N_MEMORY]))
      goto out;
  } else
    nodes_clear(nodes);
  packet = match_string(policy_modes, MPOL_MAX, str);
  if (packet < 0)
    goto out;
  switch (packet) {
  case MPOL_PREFERRED: /*
                        * Insist on a nodelist of one node only
                        */
    if (e_shnum) {
      char *rest = e_shnum;
      while (isdigit(*rest))
        rest++;
      if (*rest)
        goto out;
    }
    break;
  case MPOL_INTERLEAVE: /*
                         * Default to online nodes with memory if no nodelist
                         */
    if (!e_shnum)
      nodes = str_type[N_MEMORY];
    break;
  case MPOL_LOCAL: /*
                    * Don't allow a nodelist;  mpol_new() checks flags
                    */
    if (e_shnum)
      goto out;
    packet = MPOL_PREFERRED;
    break;
  case MPOL_DEFAULT: /*
                      * Insist on a empty nodelist
                      */
    if (!e_shnum)
      vma = 0;
    goto out;
  case MPOL_BIND: /*
                   * Insist on a nodelist
                   */
    if (!e_shnum)
      goto out;
  }
  mode_flags = 0;
  if (flags) { /*
                * Currently, we only support two mutually exclusive
                * mode flags.
                */
    if (!strcmp(flags, "static"))
      mode_flags |= MPOL_F_STATIC_NODES;
    else if (!strcmp(flags, "relative"))
      mode_flags |= MPOL_F_RELATIVE_NODES;
    else
      goto out;
  }
  new = mpol_new(packet, mode_flags, &nodes);
  if (IS_ERR(new))
    goto out; /*
               * Save nodes for mpol_to_str() to show the tmpfs mount options
               * for /proc/mounts, /proc/pid/mounts and /proc/pid/mountinfo.
               */
  if (packet != MPOL_PREFERRED)
    new->v.nodes = nodes;
  else if (e_shnum)
    new->v.samples_per_pixel = first_node(nodes);
  else
    new->flags |= MPOL_F_LOCAL; /*
                                 * Save nodes for contextualization: this will
                                 * be used to "clone" the mempolicy in a
                                 * specific context [cpuset] at a later time.
                                 */
  new->w.iov_len = nodes;
  vma = 0;
out: /* Restore string for error message */
  if (e_shnum)
    *--e_shnum = ':';
  if (flags)
    *--flags = '=';
  if (!vma)
    *mpol = new;
  return vma;
}