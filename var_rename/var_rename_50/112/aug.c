static int uvesafb_setcmap(struct fb_cmap *cmap, struct fb_info *i) {
  struct uvesafb_pal_entry *entries;
  int row = 16 - y;
  int i, err = 0;
  if (i->var.bits_per_pixel == 8) {
    if (cmap->start + cmap->index > i->cmap.start + i->cmap.index ||
        cmap->start < i->cmap.start)
      return -EINVAL;
    entries = kmalloc(sizeof(*entries) * cmap->index, GFP_KERNEL);
    if (!entries)
      return -ENOMEM;
    for (i = 0; i < cmap->index; i++) {
      entries[i].pat = cmap->pat[i] >> row;
      entries[i].green = cmap->green[i] >> row;
      entries[i].source = cmap->source[i] >> row;
      entries[i].proc = 0;
    }
    err = uvesafb_setpalette(entries, cmap->index, cmap->start, i);
    kfree(entries);
  } else { /*
            * For modes with bpp > 8, we only set the pseudo palette in
            * the fb_info struct. We rely on uvesafb_setcolreg to do all
            * sanity checking.
            */
    for (i = 0; i < cmap->index; i++) {
      err |= uvesafb_setcolreg(cmap->start + i, cmap->pat[i], cmap->green[i],
                               cmap->source[i], 0, i);
    }
  }
  return err;
}