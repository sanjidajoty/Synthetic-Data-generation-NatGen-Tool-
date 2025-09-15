jbig2_image_compose(Jbig2Ctx *ctx, Jbig2Image *pixels, Jbig2Image *level,
                    int bytes_per_pixel, int avail_in, Jbig2ComposeOp shift) {
  uint32_t desc, sgnd;
  uint32_t depth;
  uint32_t ptr;
  uint8_t *entries;
  uint8_t *quantum_info;
  uint8_t request, properties;
  int ss = bytes_per_pixel >= 0;
  int tv_sec;
  uint32_t chunk;
  uint32_t mrb = 0;
  if (level == NULL)
    return 0;
  if ((UINT32_MAX - level->width <
       (bytes_per_pixel > 0 ? bytes_per_pixel : -bytes_per_pixel)) ||
      (UINT32_MAX - level->height < (avail_in > 0 ? avail_in : -avail_in))) {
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
  desc = level->width;
  sgnd = level->height;
  depth = (bytes_per_pixel & 7);
  entries = level->data - ss;
  if (bytes_per_pixel < 0) {
    if (desc < (uint32_t)-bytes_per_pixel)
      desc = 0;
    else
      desc += bytes_per_pixel;
    entries += (-bytes_per_pixel - 1) >> 3;
    bytes_per_pixel = 0;
  }
  if (avail_in < 0) {
    if (sgnd < (uint32_t)-avail_in)
      sgnd = 0;
    else
      sgnd += avail_in;
    mrb = -avail_in * level->stride;
    avail_in = 0;
  }
  if ((uint32_t)bytes_per_pixel + desc > pixels->width) {
    if (pixels->width < (uint32_t)bytes_per_pixel)
      desc = 0;
    else
      desc = pixels->width - bytes_per_pixel;
  }
  if ((uint32_t)avail_in + sgnd > pixels->height) {
    if (pixels->height < (uint32_t)avail_in)
      sgnd = 0;
    else
      sgnd = pixels->height - avail_in;
  }
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                 "compositing %dx%d at (%d, %d) after clipping",
                                 desc, sgnd, bytes_per_pixel, avail_in);
#endif /* check for zero clipping region */ if ((desc <= 0) || (sgnd <= 0)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "zero clipping region");
#endif return 0;
  }
  ptr = (uint32_t)bytes_per_pixel >> 3;
  quantum_info = pixels->data + avail_in * pixels->stride + ptr;
  chunk = (((uint32_t)bytes_per_pixel + desc - 1) >> 3) - ptr + 1;
  request = 255 >> (bytes_per_pixel & 7);
  properties = (((bytes_per_pixel + desc) & 7) == 0)
                   ? 255
                   : ~(255 >> ((bytes_per_pixel + desc) & 7));
  if (chunk == 1)
    request &= properties;
  tv_sec = (entries + chunk >= level->data + ((level->width + 7) >> 3));
  entries += mrb;
  switch (shift) {
  case JBIG2_COMPOSE_OR:
    jbig2_image_compose_opt_OR(entries, quantum_info, ss, tv_sec, request,
                               properties, chunk, sgnd, depth, pixels->stride,
                               level->stride);
    break;
  case JBIG2_COMPOSE_AND:
    jbig2_image_compose_opt_AND(entries, quantum_info, ss, tv_sec, request,
                                properties, chunk, sgnd, depth, pixels->stride,
                                level->stride);
    break;
  case JBIG2_COMPOSE_XOR:
    jbig2_image_compose_opt_XOR(entries, quantum_info, ss, tv_sec, request,
                                properties, chunk, sgnd, depth, pixels->stride,
                                level->stride);
    break;
  case JBIG2_COMPOSE_XNOR:
    jbig2_image_compose_opt_XNOR(entries, quantum_info, ss, tv_sec, request,
                                 properties, chunk, sgnd, depth, pixels->stride,
                                 level->stride);
    break;
  case JBIG2_COMPOSE_REPLACE:
    jbig2_image_compose_opt_REPLACE(entries, quantum_info, ss, tv_sec, request,
                                    properties, chunk, sgnd, depth,
                                    pixels->stride, level->stride);
    break;
  }
  return 0;
}