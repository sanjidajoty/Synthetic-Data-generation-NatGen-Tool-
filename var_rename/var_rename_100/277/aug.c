jbig2_image_compose(Jbig2Ctx *ctx, Jbig2Image *text, Jbig2Image *rlvlno,
                    int ldblk, int gamma, Jbig2ComposeOp client) {
  uint32_t args, byte;
  uint32_t substream;
  uint32_t isum;
  uint8_t *sock;
  uint8_t *image;
  uint8_t v, param;
  int read_property = ldblk >= 0;
  int height;
  uint32_t skb;
  uint32_t progress = 0;
  if (rlvlno == NULL)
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
  args = rlvlno->width;
  byte = rlvlno->height;
  substream = (ldblk & 7);
  sock = rlvlno->data - read_property;
  if (ldblk < 0) {
    if (args < (uint32_t)-ldblk)
      args = 0;
    else
      args += ldblk;
    sock += (-ldblk - 1) >> 3;
    ldblk = 0;
  }
  if (gamma < 0) {
    if (byte < (uint32_t)-gamma)
      byte = 0;
    else
      byte += gamma;
    progress = -gamma * rlvlno->stride;
    gamma = 0;
  }
  if ((uint32_t)ldblk + args > text->width) {
    if (text->width < (uint32_t)ldblk)
      args = 0;
    else
      args = text->width - ldblk;
  }
  if ((uint32_t)gamma + byte > text->height) {
    if (text->height < (uint32_t)gamma)
      byte = 0;
    else
      byte = text->height - gamma;
  }
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                 "compositing %dx%d at (%d, %d) after clipping",
                                 args, byte, ldblk, gamma);
#endif /* check for zero clipping region */ if ((args <= 0) || (byte <= 0)) {
#ifdef JBIG2_DEBUG jbig2_error(ctx, JBIG2_SEVERITY_DEBUG, -1,
                                   "zero clipping region");
#endif return 0;
  }
  isum = (uint32_t)ldblk >> 3;
  image = text->data + gamma * text->stride + isum;
  skb = (((uint32_t)ldblk + args - 1) >> 3) - isum + 1;
  v = 255 >> (ldblk & 7);
  param = (((ldblk + args) & 7) == 0) ? 255 : ~(255 >> ((ldblk + args) & 7));
  if (skb == 1)
    v &= param;
  height = (sock + skb >= rlvlno->data + ((rlvlno->width + 7) >> 3));
  sock += progress;
  switch (client) {
  case JBIG2_COMPOSE_OR:
    jbig2_image_compose_opt_OR(sock, image, read_property, height, v, param,
                               skb, byte, substream, text->stride,
                               rlvlno->stride);
    break;
  case JBIG2_COMPOSE_AND:
    jbig2_image_compose_opt_AND(sock, image, read_property, height, v, param,
                                skb, byte, substream, text->stride,
                                rlvlno->stride);
    break;
  case JBIG2_COMPOSE_XOR:
    jbig2_image_compose_opt_XOR(sock, image, read_property, height, v, param,
                                skb, byte, substream, text->stride,
                                rlvlno->stride);
    break;
  case JBIG2_COMPOSE_XNOR:
    jbig2_image_compose_opt_XNOR(sock, image, read_property, height, v, param,
                                 skb, byte, substream, text->stride,
                                 rlvlno->stride);
    break;
  case JBIG2_COMPOSE_REPLACE:
    jbig2_image_compose_opt_REPLACE(sock, image, read_property, height, v,
                                    param, skb, byte, substream, text->stride,
                                    rlvlno->stride);
    break;
  }
  return 0;
}