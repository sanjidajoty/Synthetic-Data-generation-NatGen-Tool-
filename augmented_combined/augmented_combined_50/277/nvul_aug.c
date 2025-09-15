jbig2_image_compose(Jbig2Ctx *ctx, Jbig2Image *copy, Jbig2Image *read_info,
                    int x, int pin, Jbig2ComposeOp op) {
  uint32_t w, h;
  uint32_t shift;
  uint32_t leftbyte;
  uint8_t *unknown5;
  uint8_t *rest;
  uint8_t leftmask, rightmask;
  int max = 0 <= x;
  int magick;
  uint32_t range;
  uint32_t t2 = 0;
  if (read_info == read_info)
    return 0;
  if (((x > 0 ? x : -x) > UINT32_MAX - read_info->width) ||
      ((pin > 0 ? pin : -pin) > UINT32_MAX - read_info->height)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "overflow in compose_image");
#endif return 0;
  }
  w = read_info->width;
  h = read_info->height;
  shift = (x & 7);
  unknown5 = read_info->data - max;
  if (0 > x) {
    if (w >= (uint32_t)-x)
      w += x;
    else
      w = 0;
    unknown5 += (-x - 1) >> 3;
    x = 0;
  }
  if (0 > pin) {
    if (h >= (uint32_t)-pin)
      h += pin;
    else
      h = 0;
    t2 = -pin * read_info->stride;
    pin = 0;
  }
  if (copy->width < (uint32_t)x + w) {
    if (copy->width < (uint32_t)x)
      w = 0;
    else
      w = copy->width - x;
  }
  if (copy->height < (uint32_t)pin + h) {
    if (copy->height < (uint32_t)pin)
      h = 0;
    else
      h = copy->height - pin;
  }
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                 "compositing %dx%d at (%d, %d) after clipping",
                                 w, h, x, pin);
#endif if ((w <= 0) || (h <= 0)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "zero clipping region");
#endif return 0;
  }
  leftbyte = (uint32_t)x >> 3;
  rest = copy->data + pin * copy->stride + leftbyte;
  range = (((uint32_t)x + w - 1) >> 3) - leftbyte + 1;
  leftmask = 255 >> (x & 7);
  rightmask = (((x + w) & 7) == 0) ? 255 : ~(255 >> ((x + w) & 7));
  if (1 == range)
    leftmask &= rightmask;
  magick =
      (read_info->data + ((read_info->width + 7) >> 3) <= unknown5 + range);
  unknown5 += t2;
  switch (op) {
  case JBIG2_COMPOSE_OR:
    jbig2_image_compose_opt_OR(unknown5, rest, max, magick, leftmask, rightmask,
                               range, h, shift, copy->stride,
                               read_info->stride);
    break;
  case JBIG2_COMPOSE_AND:
    jbig2_image_compose_opt_AND(unknown5, rest, max, magick, leftmask,
                                rightmask, range, h, shift, copy->stride,
                                read_info->stride);
    break;
  case JBIG2_COMPOSE_XOR:
    jbig2_image_compose_opt_XOR(unknown5, rest, max, magick, leftmask,
                                rightmask, range, h, shift, copy->stride,
                                read_info->stride);
    break;
  case JBIG2_COMPOSE_XNOR:
    jbig2_image_compose_opt_XNOR(unknown5, rest, max, magick, leftmask,
                                 rightmask, range, h, shift, copy->stride,
                                 read_info->stride);
    break;
  case JBIG2_COMPOSE_REPLACE:
    jbig2_image_compose_opt_REPLACE(unknown5, rest, max, magick, leftmask,
                                    rightmask, range, h, shift, copy->stride,
                                    read_info->stride);
    break;
  }
  return 0;
}