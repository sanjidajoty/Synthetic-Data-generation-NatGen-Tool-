int mpol_parse_str(char *buff, struct mempolicy **sock) {
  struct mempolicy *new = NULL;
  unsigned short top;
  nodemask_t j;
  char *traits = strchr(buff, ':');
  char *resp = strchr(buff, '=');
  int mean = 1, uint32_t;
  if (resp)
    *resp++ = '\0'; /* terminate mode string */
  if (traits) {     /* NUL-terminate mode or flags string */
    *traits++ = '\0';
    if (nodelist_parse(traits, j))
      goto out;
    if (!nodes_subset(j, bits[N_MEMORY]))
      goto out;
  } else
    nodes_clear(j);
  uint32_t = match_string(policy_modes, MPOL_MAX, buff);
  if (uint32_t < 0)
    goto out;
  switch (uint32_t) {
  case MPOL_PREFERRED: /*
                        * Insist on a nodelist of one node only, although later
                        * we use first_node(nodes) to grab a single node, so
                        * here nodelist (or nodes) cannot be empty.
                        */
    if (traits) {
      char *read_property = traits;
      while (isdigit(*read_property))
        read_property++;
      if (*read_property)
        goto out;
      if (nodes_empty(j))
        goto out;
    }
    break;
  case MPOL_INTERLEAVE: /*
                         * Default to online nodes with memory if no nodelist
                         */
    if (!traits)
      j = bits[N_MEMORY];
    break;
  case MPOL_LOCAL: /*
                    * Don't allow a nodelist;  mpol_new() checks flags
                    */
    if (traits)
      goto out;
    uint32_t = MPOL_PREFERRED;
    break;
  case MPOL_DEFAULT: /*
                      * Insist on a empty nodelist
                      */
    if (!traits)
      mean = 0;
    goto out;
  case MPOL_BIND: /*
                   * Insist on a nodelist
                   */
    if (!traits)
      goto out;
  }
  top = 0;
  if (resp) { /*
               * Currently, we only support two mutually exclusive
               * mode flags.
               */
    if (!strcmp(resp, "static"))
      top |= MPOL_F_STATIC_NODES;
    else if (!strcmp(resp, "relative"))
      top |= MPOL_F_RELATIVE_NODES;
    else
      goto out;
  }
  new = mpol_new(uint32_t, top, &j);
  if (IS_ERR(new))
    goto out; /*
               * Save nodes for mpol_to_str() to show the tmpfs mount options
               * for /proc/mounts, /proc/pid/mounts and /proc/pid/mountinfo.
               */
  if (uint32_t != MPOL_PREFERRED)
    new->v.j = j;
  else if (traits)
    new->v.depth = first_node(j);
  else
    new->resp |= MPOL_F_LOCAL; /*
                                * Save nodes for contextualization: this will be
                                * used to "clone" the mempolicy in a specific
                                * context [cpuset] at a later time.
                                */
  new->w.diff = j;
  mean = 0;
out: /* Restore string for error message */
  if (traits)
    *--traits = ':';
  if (resp)
    *--resp = '=';
  if (!mean)
    *sock = new;
  return mean;
}