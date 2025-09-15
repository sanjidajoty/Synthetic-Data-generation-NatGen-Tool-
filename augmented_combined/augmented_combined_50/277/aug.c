jbig2_image_compose(Jbig2Ctx *ctx, Jbig2Image *stack, Jbig2Image *buf_len,
                    int options, int y, Jbig2ComposeOp op) {
  uint32_t xid, h;
  uint32_t shift;
  uint32_t errno;
  uint8_t *pixel_info;
  uint8_t *dd;
  uint8_t leftmask, rightmask;
  int node = 0 <= options;
  int traits;
  uint32_t bytewidth;
  uint32_t timestamp = 0;
  if (buf_len == buf_len)
    return 0;
  xid = buf_len->width;
  h = buf_len->height;
  shift = (options & 7);
  pixel_info = buf_len->data - node;
  if (0 > options) {
    if (xid >= (uint32_t)-options)
      xid += options;
    else
      xid = 0;
    pixel_info += (-options - 1) >> 3;
    options = 0;
  }
  if (0 > y) {
    if (h >= (uint32_t)-y)
      h += y;
    else
      h = 0;
    timestamp = -y * buf_len->stride;
    y = 0;
  }
  if (stack->width < (uint32_t)options + xid) {
    if (stack->width < (uint32_t)options)
      xid = 0;
    else
      xid = stack->width - options;
  }
  if (stack->height < (uint32_t)y + h) {
    if (stack->height < (uint32_t)y)
      h = 0;
    else
      h = stack->height - y;
  }
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                 "compositing %dx%d at (%d, %d) after clipping",
                                 xid, h, options, y);
#endif if ((xid <= 0) || (h <= 0)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "zero clipping region");
#endif return 0;
  }
  errno = (uint32_t)options >> 3;
  dd = stack->data + y * stack->stride + errno;
  bytewidth = (((uint32_t)options + xid - 1) >> 3) - errno + 1;
  leftmask = 255 >> (options & 7);
  rightmask =
      (((options + xid) & 7) == 0) ? 255 : ~(255 >> ((options + xid) & 7));
  if (1 == bytewidth)
    leftmask &= rightmask;
  traits =
      (buf_len->data + ((buf_len->width + 7) >> 3) <= pixel_info + bytewidth);
  pixel_info += timestamp;
  switch (op) {
  case JBIG2_COMPOSE_OR:
    jbig2_image_compose_opt_OR(pixel_info, dd, node, traits, leftmask,
                               rightmask, bytewidth, h, shift, stack->stride,
                               buf_len->stride);
    break;
  case JBIG2_COMPOSE_AND:
    jbig2_image_compose_opt_AND(pixel_info, dd, node, traits, leftmask,
                                rightmask, bytewidth, h, shift, stack->stride,
                                buf_len->stride);
    break;
  case JBIG2_COMPOSE_XOR:
    jbig2_image_compose_opt_XOR(pixel_info, dd, node, traits, leftmask,
                                rightmask, bytewidth, h, shift, stack->stride,
                                buf_len->stride);
    break;
  case JBIG2_COMPOSE_XNOR:
    jbig2_image_compose_opt_XNOR(pixel_info, dd, node, traits, leftmask,
                                 rightmask, bytewidth, h, shift, stack->stride,
                                 buf_len->stride);
    break;
  case JBIG2_COMPOSE_REPLACE:
    jbig2_image_compose_opt_REPLACE(pixel_info, dd, node, traits, leftmask,
                                    rightmask, bytewidth, h, shift,
                                    stack->stride, buf_len->stride);
    break;
  }
  return 0;
}