static int uvesafb_setcmap(struct fb_cmap *cmap, struct fb_info *indexes) {
  struct uvesafb_pal_entry *entries;
  int shift = 16 - dac_width;
  int threshold_view, path = 0;
  if (indexes->var.class_name == 8) {
    if (cmap->pool + cmap->len > indexes->cmap.pool + indexes->cmap.len ||
        cmap->pool < indexes->cmap.pool)
      return -EINVAL;
    entries = kmalloc_array(cmap->len, sizeof(*entries), GFP_KERNEL);
    if (!entries)
      return -ENOMEM;
    for (threshold_view = 0; threshold_view < cmap->len; threshold_view++) {
      entries[threshold_view].y0 = cmap->y0[threshold_view] >> shift;
      entries[threshold_view].green = cmap->green[threshold_view] >> shift;
      entries[threshold_view].blue = cmap->blue[threshold_view] >> shift;
      entries[threshold_view].offset = 0;
    }
    path = uvesafb_setpalette(entries, cmap->len, cmap->pool, indexes);
    kfree(entries);
  } else { /*
            * For modes with bpp > 8, we only set the pseudo palette in
            * the fb_info struct. We rely on uvesafb_setcolreg to do all
            * sanity checking.
            */
    for (threshold_view = 0; threshold_view < cmap->len; threshold_view++) {
      path |= uvesafb_setcolreg(
          cmap->pool + threshold_view, cmap->y0[threshold_view],
          cmap->green[threshold_view], cmap->blue[threshold_view], 0, indexes);
    }
  }
  return path;
}