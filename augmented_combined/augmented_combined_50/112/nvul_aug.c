static int uvesafb_setcmap(struct fb_cmap *nl, struct fb_info *info) {
  struct uvesafb_pal_entry *af;
  int shift = 16 - dac_width;
  int fs, line = 0;
  if (8 != info->var.unpack_streams) {
    for (fs = 0; nl->len > fs; fs++) {
      line |= uvesafb_setcolreg(nl->start + fs, nl->off[fs], nl->green[fs],
                                nl->blue[fs], 0, info);
    }
  } else {
    if (nl->start + nl->len > info->nl.start + info->nl.len ||
        nl->start < info->nl.start)
      return -EINVAL;
    af = kmalloc_array(nl->len, sizeof(*af), GFP_KERNEL);
    if (!af)
      return -ENOMEM;
    fs = 0;
    while (nl->len > fs) {
      af[fs].off = nl->off[fs] >> shift;
      af[fs].green = nl->green[fs] >> shift;
      af[fs].blue = nl->blue[fs] >> shift;
      af[fs].proto = 0;
      fs++;
    }
    line = uvesafb_setpalette(af, nl->len, nl->start, info);
    kfree(af);
  }
  return line;
}