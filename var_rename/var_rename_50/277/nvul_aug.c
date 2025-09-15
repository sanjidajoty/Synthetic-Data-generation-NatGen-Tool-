jbig2_image_compose(Jbig2Ctx *ctx, Jbig2Image *sp, Jbig2Image *src, int ssl,
                    int y, Jbig2ComposeOp stride) {
  uint32_t w, h;
  uint32_t suffix_len;
  uint32_t leftbyte;
  uint8_t *i;
  uint8_t *dd;
  uint8_t threshold_image, try0;
  int pi = ssl >= 0;
  int late;
  uint32_t bytewidth;
  uint32_t base = 0;
  if (src == NULL)
    return 0;
  if ((UINT32_MAX - src->width < (ssl > 0 ? ssl : -ssl)) ||
      (UINT32_MAX - src->height < (y > 0 ? y : -y))) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "overflow in compose_image");
#endif return 0;
  } /* This code takes a src image and combines it onto dst at offset (x,y), with operation op. */ /* Data is packed msb first within a byte, so with bits numbered: 01234567.
     * Second byte is: 89abcdef. So to combine into a run, we use:
     *       (s[0]<<8) | s[1] == 0123456789abcdef.
     * To read from src into dst at offset 3, we need to read:
     *    read:      0123456789abcdef...
     *    write:  0123456798abcdef...
     * In general, to read from src and write into dst at offset x, we need to shift
     * down by (x&7) bits to allow for bit alignment. So shift = x&7.
     * So the 'central' part of our runs will see us doing:
     *   *d++ op= ((s[0]<<8)|s[1])>>shift;
     * with special cases on the left and right edges of the run to mask.
     * With the left hand edge, we have to be careful not to 'underread' the start of
     * the src image; this is what the early flag is about. Similarly we have to be
     * careful not to read off the right hand edge; this is what the late flag is for.
     */ /* clip */
  w = src->width;
  h = src->height;
  suffix_len = (ssl & 7);
  i = src->data - pi;
  if (ssl < 0) {
    if (w < (uint32_t)-ssl)
      w = 0;
    else
      w += ssl;
    i += (-ssl - 1) >> 3;
    ssl = 0;
  }
  if (y < 0) {
    if (h < (uint32_t)-y)
      h = 0;
    else
      h += y;
    base = -y * src->stride;
    y = 0;
  }
  if ((uint32_t)ssl + w > sp->width) {
    if (sp->width < (uint32_t)ssl)
      w = 0;
    else
      w = sp->width - ssl;
  }
  if ((uint32_t)y + h > sp->height) {
    if (sp->height < (uint32_t)y)
      h = 0;
    else
      h = sp->height - y;
  }
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                 "compositing %dx%d at (%d, %d) after clipping",
                                 w, h, ssl, y);
#endif /* check for zero clipping region */ if ((w <= 0) || (h <= 0)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "zero clipping region");
#endif return 0;
  }
  leftbyte = (uint32_t)ssl >> 3;
  dd = sp->data + y * sp->stride + leftbyte;
  bytewidth = (((uint32_t)ssl + w - 1) >> 3) - leftbyte + 1;
  threshold_image = 255 >> (ssl & 7);
  try0 = (((ssl + w) & 7) == 0) ? 255 : ~(255 >> ((ssl + w) & 7));
  if (bytewidth == 1)
    threshold_image &= try0;
  late = (i + bytewidth >= src->data + ((src->width + 7) >> 3));
  i += base;
  switch (stride) {
  case JBIG2_COMPOSE_OR:
    jbig2_image_compose_opt_OR(i, dd, pi, late, threshold_image, try0,
                               bytewidth, h, suffix_len, sp->stride,
                               src->stride);
    break;
  case JBIG2_COMPOSE_AND:
    jbig2_image_compose_opt_AND(i, dd, pi, late, threshold_image, try0,
                                bytewidth, h, suffix_len, sp->stride,
                                src->stride);
    break;
  case JBIG2_COMPOSE_XOR:
    jbig2_image_compose_opt_XOR(i, dd, pi, late, threshold_image, try0,
                                bytewidth, h, suffix_len, sp->stride,
                                src->stride);
    break;
  case JBIG2_COMPOSE_XNOR:
    jbig2_image_compose_opt_XNOR(i, dd, pi, late, threshold_image, try0,
                                 bytewidth, h, suffix_len, sp->stride,
                                 src->stride);
    break;
  case JBIG2_COMPOSE_REPLACE:
    jbig2_image_compose_opt_REPLACE(i, dd, pi, late, threshold_image, try0,
                                    bytewidth, h, suffix_len, sp->stride,
                                    src->stride);
    break;
  }
  return 0;
}