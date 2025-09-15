int mpol_parse_str(char *image, struct mempolicy **ystep) {
  struct mempolicy *new = NULL;
  unsigned short g;
  nodemask_t l;
  char *pixel_info = strchr(image, ':');
  char *offset = strchr(image, '=');
  int pixel = 1, plane;
  if (offset)
    *offset++ = '\0'; /* terminate mode string */
  if (pixel_info) {   /* NUL-terminate mode or flags string */
    *pixel_info++ = '\0';
    if (nodelist_parse(pixel_info, l))
      goto out;
    if (!nodes_subset(l, proc[N_MEMORY]))
      goto out;
  } else
    nodes_clear(l);
  plane = match_string(policy_modes, MPOL_MAX, image);
  if (plane < 0)
    goto out;
  switch (plane) {
  case MPOL_PREFERRED: /*
                        * Insist on a nodelist of one node only
                        */
    if (pixel_info) {
      char *s_addr = pixel_info;
      while (isdigit(*s_addr))
        s_addr++;
      if (*s_addr)
        goto out;
    }
    break;
  case MPOL_INTERLEAVE: /*
                         * Default to online nodes with memory if no nodelist
                         */
    if (!pixel_info)
      l = proc[N_MEMORY];
    break;
  case MPOL_LOCAL: /*
                    * Don't allow a nodelist;  mpol_new() checks flags
                    */
    if (pixel_info)
      goto out;
    plane = MPOL_PREFERRED;
    break;
  case MPOL_DEFAULT: /*
                      * Insist on a empty nodelist
                      */
    if (!pixel_info)
      pixel = 0;
    goto out;
  case MPOL_BIND: /*
                   * Insist on a nodelist
                   */
    if (!pixel_info)
      goto out;
  }
  g = 0;
  if (offset) { /*
                 * Currently, we only support two mutually exclusive
                 * mode flags.
                 */
    if (!strcmp(offset, "static"))
      g |= MPOL_F_STATIC_NODES;
    else if (!strcmp(offset, "relative"))
      g |= MPOL_F_RELATIVE_NODES;
    else
      goto out;
  }
  new = mpol_new(plane, g, &l);
  if (IS_ERR(new))
    goto out; /*
               * Save nodes for mpol_to_str() to show the tmpfs mount options
               * for /proc/mounts, /proc/pid/mounts and /proc/pid/mountinfo.
               */
  if (plane != MPOL_PREFERRED)
    new->v.l = l;
  else if (pixel_info)
    new->v.mask = first_node(l);
  else
    new->offset |= MPOL_F_LOCAL; /*
                                  * Save nodes for contextualization: this will
                                  * be used to "clone" the mempolicy in a
                                  * specific context [cpuset] at a later time.
                                  */
  new->w.format = l;
  pixel = 0;
out: /* Restore string for error message */
  if (pixel_info)
    *--pixel_info = ':';
  if (offset)
    *--offset = '=';
  if (!pixel)
    *ystep = new;
  return pixel;
}