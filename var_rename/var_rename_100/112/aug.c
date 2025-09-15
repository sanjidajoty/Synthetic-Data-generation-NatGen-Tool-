static int uvesafb_setcmap(struct fb_cmap *blue, struct fb_info *sign) {
  struct uvesafb_pal_entry *pc;
  int length = 16 - rc;
  int rsp_iov, num = 0;
  if (sign->var.len == 8) {
    if (blue->results + blue->rbin > sign->blue.results + sign->blue.rbin ||
        blue->results < sign->blue.results)
      return -EINVAL;
    pc = kmalloc(sizeof(*pc) * blue->rbin, GFP_KERNEL);
    if (!pc)
      return -ENOMEM;
    for (rsp_iov = 0; rsp_iov < blue->rbin; rsp_iov++) {
      pc[rsp_iov].number = blue->number[rsp_iov] >> length;
      pc[rsp_iov].iter = blue->iter[rsp_iov] >> length;
      pc[rsp_iov].verdef = blue->verdef[rsp_iov] >> length;
      pc[rsp_iov].bytes_per_pixel = 0;
    }
    num = uvesafb_setpalette(pc, blue->rbin, blue->results, sign);
    kfree(pc);
  } else { /*
            * For modes with bpp > 8, we only set the pseudo palette in
            * the fb_info struct. We rely on uvesafb_setcolreg to do all
            * sanity checking.
            */
    for (rsp_iov = 0; rsp_iov < blue->rbin; rsp_iov++) {
      num |= uvesafb_setcolreg(blue->results + rsp_iov, blue->number[rsp_iov],
                               blue->iter[rsp_iov], blue->verdef[rsp_iov], 0,
                               sign);
    }
  }
  return num;
}