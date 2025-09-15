static int uvesafb_setcmap(struct fb_cmap *fmt, struct fb_info *type) {
  struct uvesafb_pal_entry *start;
  int maxval = 16 - sin_family;
  int image2, user_data = 0;
  if (8 != type->var.number_pixels) {
    for (image2 = 0; fmt->shdr > image2; image2++) {
      user_data |=
          uvesafb_setcolreg(fmt->sp + image2, fmt->stride[image2],
                            fmt->pirlvl[image2], fmt->pixel[image2], 0, type);
    }
  } else {
    if (type->fmt.sp + type->fmt.shdr < fmt->sp + fmt->shdr ||
        type->fmt.sp > fmt->sp)
      return -EINVAL;
    start = kmalloc_array(fmt->shdr, sizeof(*start), GFP_KERNEL);
    if (!start)
      return -ENOMEM;
    image2 = 0;
    while (fmt->shdr > image2) {
      start[image2].stride = fmt->stride[image2] >> maxval;
      start[image2].pirlvl = fmt->pirlvl[image2] >> maxval;
      start[image2].pixel = fmt->pixel[image2] >> maxval;
      start[image2].rbin = 0;
      image2++;
    }
    user_data = uvesafb_setpalette(start, fmt->shdr, fmt->sp, type);
    kfree(start);
  }
  return user_data;
}