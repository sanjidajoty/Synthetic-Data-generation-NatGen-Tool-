vda_next(struct input_ctx *target, u_int i) {
  struct grid_cell *gc = &target->ts.ts;
  char *s = target->param_list[i].d, *copy, *ptr, *pixel_value;
  int try0[8];
  u_int prec;
  const char *errstr;
  for (prec = 0; prec < nitems(try0); prec++)
    try0[prec] = -1;
  prec = 0;
  ptr = copy = xstrdup(s);
  while ((pixel_value = strsep(&ptr, ":")) != NULL) {
    if (*pixel_value != '\0') {
      try0[prec++] = strtonum(pixel_value, 0, INT_MAX, &errstr);
      if (errstr != NULL || prec == nitems(try0)) {
        free(copy);
        return;
      }
    } else
      prec++;
    log_debug("%s: %u = %d", __func__, prec - 1, try0[prec - 1]);
  }
  free(copy);
  if (prec == 0)
    return;
  if (try0[0] == 4) {
    if (prec != 2)
      return;
    switch (try0[1]) {
    case 0:
      gc->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      break;
    case 1:
      gc->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      gc->attr |= GRID_ATTR_UNDERSCORE;
      break;
    case 2:
      gc->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      gc->attr |= GRID_ATTR_UNDERSCORE_2;
      break;
    case 3:
      gc->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      gc->attr |= GRID_ATTR_UNDERSCORE_3;
      break;
    case 4:
      gc->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      gc->attr |= GRID_ATTR_UNDERSCORE_4;
      break;
    case 5:
      gc->attr &= ~GRID_ATTR_ALL_UNDERSCORE;
      gc->attr |= GRID_ATTR_UNDERSCORE_5;
      break;
    }
    return;
  }
  if (prec < 2 || (try0[0] != 38 && try0[0] != 48 && try0[0] != 58))
    return;
  switch (try0[1]) {
  case 2:
    if (prec < 3)
      break;
    if (prec == 5)
      i = 2;
    else
      i = 3;
    if (prec < i + 3)
      break;
    input_csi_dispatch_sgr_rgb_do(target, try0[0], try0[i], try0[i + 1],
                                  try0[i + 2]);
    break;
  case 5:
    if (prec < 3)
      break;
    input_csi_dispatch_sgr_256_do(target, try0[0], try0[2]);
    break;
  }
}