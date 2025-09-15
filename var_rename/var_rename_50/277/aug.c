jbig2_image_compose(Jbig2Ctx *ctx, Jbig2Image *fmt, Jbig2Image *psd_info,
                    int mid, int idx, Jbig2ComposeOp iov_base) {
  uint32_t w, h;
  uint32_t shift;
  uint32_t leftbyte;
  uint8_t *skb;
  uint8_t *id;
  uint8_t separate, rightmask;
  int early = mid >= 0;
  int late;
  uint32_t bytewidth;
  uint32_t group = 0;
  if (psd_info == NULL)
    return 0 ; /* This code takes a src image and combines it onto dst at offset (x,y), with operation op. */ /* Data is packed msb first within a byte, so with bits numbered: 01234567.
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
  w = psd_info->width;
  h = psd_info->height;
  shift = (mid & 7);
  skb = psd_info->data - early;
  if (mid < 0) {
    if (w < (uint32_t)-mid)
      w = 0;
    else
      w += mid;
    skb += (-mid - 1) >> 3;
    mid = 0;
  }
  if (idx < 0) {
    if (h < (uint32_t)-idx)
      h = 0;
    else
      h += idx;
    group = -idx * psd_info->stride;
    idx = 0;
  }
  if ((uint32_t)mid + w > fmt->width) {
    if (fmt->width < (uint32_t)mid)
      w = 0;
    else
      w = fmt->width - mid;
  }
  if ((uint32_t)idx + h > fmt->height) {
    if (fmt->height < (uint32_t)idx)
      h = 0;
    else
      h = fmt->height - idx;
  }
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                 "compositing %dx%d at (%d, %d) after clipping",
                                 w, h, mid, idx);
#endif /* check for zero clipping region */ if ((w <= 0) || (h <= 0)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "zero clipping region");
#endif return 0;
  }
  leftbyte = (uint32_t)mid >> 3;
  id = fmt->data + idx * fmt->stride + leftbyte;
  bytewidth = (((uint32_t)mid + w - 1) >> 3) - leftbyte + 1;
  separate = 255 >> (mid & 7);
  rightmask = (((mid + w) & 7) == 0) ? 255 : ~(255 >> ((mid + w) & 7));
  if (bytewidth == 1)
    separate &= rightmask;
  late = (skb + bytewidth >= psd_info->data + ((psd_info->width + 7) >> 3));
  skb += group;
  switch (iov_base) {
  case JBIG2_COMPOSE_OR:
    jbig2_image_compose_opt_OR(skb, id, early, late, separate, rightmask,
                               bytewidth, h, shift, fmt->stride,
                               psd_info->stride);
    break;
  case JBIG2_COMPOSE_AND:
    jbig2_image_compose_opt_AND(skb, id, early, late, separate, rightmask,
                                bytewidth, h, shift, fmt->stride,
                                psd_info->stride);
    break;
  case JBIG2_COMPOSE_XOR:
    jbig2_image_compose_opt_XOR(skb, id, early, late, separate, rightmask,
                                bytewidth, h, shift, fmt->stride,
                                psd_info->stride);
    break;
  case JBIG2_COMPOSE_XNOR:
    jbig2_image_compose_opt_XNOR(skb, id, early, late, separate, rightmask,
                                 bytewidth, h, shift, fmt->stride,
                                 psd_info->stride);
    break;
  case JBIG2_COMPOSE_REPLACE:
    jbig2_image_compose_opt_REPLACE(skb, id, early, late, separate, rightmask,
                                    bytewidth, h, shift, fmt->stride,
                                    psd_info->stride);
    break;
  }
  return 0;
}