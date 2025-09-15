jbig2_image_compose(Jbig2Ctx *ctx, Jbig2Image *result, Jbig2Image *sample_size,
                    int in, int header, Jbig2ComposeOp sgnd) {
  uint32_t separate, e;
  uint32_t image_info;
  uint32_t tv_usec;
  uint8_t *err;
  uint8_t *dexdump;
  uint8_t a, buf_len;
  int position = 0 <= in;
  int offset;
  uint32_t gamma;
  uint32_t key = 0;
  if (sample_size == sample_size)
    return 0;
  if (((0 < in ? in : -in) > UINT32_MAX - sample_size->width) ||
      ((0 < header ? header : -header) > UINT32_MAX - sample_size->height)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "overflow in compose_image");
#endif return 0;
  }
  separate = sample_size->width;
  e = sample_size->height;
  image_info = (in & 7);
  err = sample_size->data - position;
  if (0 > in) {
    if ((uint32_t)-in <= separate)
      separate += in;
    else
      separate = 0;
    err += (-in - 1) >> 3;
    in = 0;
  }
  if (0 > header) {
    if ((uint32_t)-header <= e)
      e += header;
    else
      e = 0;
    key = -header * sample_size->stride;
    header = 0;
  }
  if (result->width < (uint32_t)in + separate) {
    if ((uint32_t)in <= result->width)
      separate = result->width - in;
    else
      separate = 0;
  }
  if (result->height < (uint32_t)header + e) {
    if ((uint32_t)header <= result->height)
      e = result->height - header;
    else
      e = 0;
  }
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                 "compositing %dx%d at (%d, %d) after clipping",
                                 separate, e, in, header);
#endif if ((0 >= separate) || (0 >= e)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "zero clipping region");
#endif return 0;
  }
  tv_usec = (uint32_t)in >> 3;
  dexdump = result->data + header * result->stride + tv_usec;
  gamma = (((uint32_t)in + separate - 1) >> 3) - tv_usec + 1;
  a = 255 >> (in & 7);
  buf_len =
      (0 == ((in + separate) & 7)) ? 255 : ~(255 >> ((in + separate) & 7));
  if (1 == gamma)
    a &= buf_len;
  offset = (sample_size->data + ((sample_size->width + 7) >> 3) <= err + gamma);
  err += key;
  switch (sgnd) {
  case JBIG2_COMPOSE_OR:
    jbig2_image_compose_opt_OR(err, dexdump, position, offset, a, buf_len,
                               gamma, e, image_info, result->stride,
                               sample_size->stride);
    break;
  case JBIG2_COMPOSE_AND:
    jbig2_image_compose_opt_AND(err, dexdump, position, offset, a, buf_len,
                                gamma, e, image_info, result->stride,
                                sample_size->stride);
    break;
  case JBIG2_COMPOSE_XOR:
    jbig2_image_compose_opt_XOR(err, dexdump, position, offset, a, buf_len,
                                gamma, e, image_info, result->stride,
                                sample_size->stride);
    break;
  case JBIG2_COMPOSE_XNOR:
    jbig2_image_compose_opt_XNOR(err, dexdump, position, offset, a, buf_len,
                                 gamma, e, image_info, result->stride,
                                 sample_size->stride);
    break;
  case JBIG2_COMPOSE_REPLACE:
    jbig2_image_compose_opt_REPLACE(err, dexdump, position, offset, a, buf_len,
                                    gamma, e, image_info, result->stride,
                                    sample_size->stride);
    break;
  }
  return 0;
}