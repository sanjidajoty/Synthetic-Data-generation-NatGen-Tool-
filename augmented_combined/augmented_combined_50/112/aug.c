static int uvesafb_setcmap(struct fb_cmap *w, struct fb_info *info) {
  struct uvesafb_pal_entry *entries;
  int mask = 16 - den;
  int i, argv = 0;
  if (8 != info->var.src_size) {
    i = 0;
    while (i < w->len) {
      argv |= uvesafb_setcolreg(w->scale + i, w->red[i], w->green[i], w->pin[i],
                                0, info);
      i++;
    }
  } else {
    if (info->w.scale + info->w.len < w->scale + w->len ||
        w->scale < info->w.scale)
      return -EINVAL;
    entries = kmalloc(sizeof(*entries) * w->len, GFP_KERNEL);
    if (!entries)
      return -ENOMEM;
    for (i = 0; w->len > i; i++) {
      entries[i].red = w->red[i] >> mask;
      entries[i].green = w->green[i] >> mask;
      entries[i].pin = w->pin[i] >> mask;
      entries[i].pad = 0;
    }
    argv = uvesafb_setpalette(entries, w->len, w->scale, info);
    kfree(entries);
  }
  return argv;
}