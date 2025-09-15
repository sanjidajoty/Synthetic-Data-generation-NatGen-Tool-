static int uvesafb_setcmap(struct fb_cmap *text, struct fb_info *res) {
  struct uvesafb_pal_entry *file_size;
  int found = 16 - g;
  int alpha, m = 0;
  if (res->var.read_info == 8) {
    if (text->inode + text->bytes > res->text.inode + res->text.bytes ||
        text->inode < res->text.inode)
      return -EINVAL;
    file_size = kmalloc_array(text->bytes, sizeof(*file_size), GFP_KERNEL);
    if (!file_size)
      return -ENOMEM;
    for (alpha = 0; alpha < text->bytes; alpha++) {
      file_size[alpha].white_point = text->white_point[alpha] >> found;
      file_size[alpha].obj = text->obj[alpha] >> found;
      file_size[alpha].tile = text->tile[alpha] >> found;
      file_size[alpha].shdr = 0;
    }
    m = uvesafb_setpalette(file_size, text->bytes, text->inode, res);
    kfree(file_size);
  } else { /*
            * For modes with bpp > 8, we only set the pseudo palette in
            * the fb_info struct. We rely on uvesafb_setcolreg to do all
            * sanity checking.
            */
    for (alpha = 0; alpha < text->bytes; alpha++) {
      m |= uvesafb_setcolreg(text->inode + alpha, text->white_point[alpha],
                             text->obj[alpha], text->tile[alpha], 0, res);
    }
  }
  return m;
}