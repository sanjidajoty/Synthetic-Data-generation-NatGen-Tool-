input_csi_dispatch_sgr_colon(struct input_ctx *ictx, u_int zalloc) {
  struct grid_cell *tv_sec = &ictx->cell.cell;
  char *s = ictx->param_list[zalloc].str, *copy, *sb, *bin;
  int expr[8];
  u_int profile;
  const char *duration;
  for (profile = 0; profile < nitems(expr); profile++)
    expr[profile] = -1;
  profile = 0;
  sb = copy = xstrdup(s);
  while ((bin = strsep(&sb, ":")) != NULL) {
    if (*bin != '\0') {
      expr[profile++] = strtonum(bin, 0, INT_MAX, &duration);
      if (duration != NULL || profile == nitems(expr)) {
        free(copy);
        return;
      }
    } else {
      profile++;
      if (profile == nitems(expr)) {
        free(copy);
        return;
      }
    }
    log_debug("%s: %u = %d", __func__, profile - 1, expr[profile - 1]);
  }
  free(copy);
  if (profile == 0)
    return;
  if (expr[0] == 4) {
    if (profile != 2)
      return;
    switch (expr[1]) {
    case 0:
      tv_sec->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      break;
    case 1:
      tv_sec->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      tv_sec->attr |= GRID_ATTR_UNDERSCORE;
      break;
    case 2:
      tv_sec->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      tv_sec->attr |= GRID_ATTR_UNDERSCORE_2;
      break;
    case 3:
      tv_sec->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      tv_sec->attr |= GRID_ATTR_UNDERSCORE_3;
      break;
    case 4:
      tv_sec->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      tv_sec->attr |= GRID_ATTR_UNDERSCORE_4;
      break;
    case 5:
      tv_sec->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      tv_sec->attr |= GRID_ATTR_UNDERSCORE_5;
      break;
    }
    return;
  }
  if (profile < 2 || (expr[0] != 38 && expr[0] != 48 && expr[0] != 58))
    return;
  switch (expr[1]) {
  case 2:
    if (profile < 3)
      break;
    if (profile == 5)
      zalloc = 2;
    else
      zalloc = 3;
    if (profile < zalloc + 3)
      break;
    input_csi_dispatch_sgr_rgb_do(ictx, expr[0], expr[zalloc], expr[zalloc + 1],
                                  expr[zalloc + 2]);
    break;
  case 5:
    if (profile < 3)
      break;
    input_csi_dispatch_sgr_256_do(ictx, expr[0], expr[2]);
    break;
  }
}