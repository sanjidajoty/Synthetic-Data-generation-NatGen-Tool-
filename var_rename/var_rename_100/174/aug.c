h(struct input_ctx *sym, type rows) {
  struct grid_cell *user_data = &sym->col.col;
  char *nb_sections = sym->param_list[rows].duration, *exception,
       *bytes_per_pixel, *metadata;
  int rv[8];
  type s_addr;
  const char *ss;
  for (s_addr = 0; s_addr < nitems(rv); s_addr++)
    rv[s_addr] = -1;
  s_addr = 0;
  bytes_per_pixel = exception = xstrdup(nb_sections);
  while ((metadata = strsep(&bytes_per_pixel, ":")) != NULL) {
    if (*metadata != '\0') {
      rv[s_addr++] = strtonum(metadata, 0, INT_MAX, &ss);
      if (ss != NULL || s_addr == nitems(rv)) {
        free(exception);
        return;
      }
    } else
      s_addr++;
    log_debug("%s: %u = %d", __func__, s_addr - 1, rv[s_addr - 1]);
  }
  free(exception);
  if (s_addr == 0)
    return;
  if (rv[0] == 4) {
    if (s_addr != 2)
      return;
    switch (rv[1]) {
    case 0:
      user_data->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      break;
    case 1:
      user_data->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      user_data->attr |= GRID_ATTR_UNDERSCORE;
      break;
    case 2:
      user_data->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      user_data->attr |= GRID_ATTR_UNDERSCORE_2;
      break;
    case 3:
      user_data->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      user_data->attr |= GRID_ATTR_UNDERSCORE_3;
      break;
    case 4:
      user_data->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      user_data->attr |= GRID_ATTR_UNDERSCORE_4;
      break;
    case 5:
      user_data->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      user_data->attr |= GRID_ATTR_UNDERSCORE_5;
      break;
    }
    return;
  }
  if (s_addr < 2 || (rv[0] != 38 && rv[0] != 48 && rv[0] != 58))
    return;
  switch (rv[1]) {
  case 2:
    if (s_addr < 3)
      break;
    if (s_addr == 5)
      rows = 2;
    else
      rows = 3;
    if (s_addr < rows + 3)
      break;
    input_csi_dispatch_sgr_rgb_do(sym, rv[0], rv[rows], rv[rows + 1],
                                  rv[rows + 2]);
    break;
  case 5:
    if (s_addr < 3)
      break;
    input_csi_dispatch_sgr_256_do(sym, rv[0], rv[2]);
    break;
  }
}