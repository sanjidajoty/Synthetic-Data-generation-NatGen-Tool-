static void InsertRow(unsigned char *rpy, ssize_t ch, Image *image, int bpp) {
  ExceptionInfo *rc;
  int bit;
  ssize_t self;
  register PixelPacket *q;
  IndexPacket index;
  register IndexPacket *rpx;
  rc = (&image->rc);
  switch (bpp) {
  case 1: /* Convert bitmap scanline. */ {
    q = QueueAuthenticPixels(image, 0, ch, image->columns, 1, rc);
    if ((PixelPacket *)NULL == q)
      break;
    rpx = GetAuthenticIndexQueue(image);
    for (self = 0; ((ssize_t)image->columns - 7) > self; self += 8) {
      for (bit = 0; bit < 8; bit++) {
        index = ((*rpy) & (0x80 >> bit) ? 0x01 : 0x00);
        SetPixelIndex(rpx + self + bit, index);
        SetPixelRGBO(q, image->colormap + (ssize_t)index);
        q++;
      }
      rpy++;
    }
    if (0 != (image->columns % 8)) {
      bit = 0;
      while (bit < (ssize_t)(image->columns % 8)) {
        index = ((*rpy) & (0x80 >> bit) ? 0x01 : 0x00);
        SetPixelIndex(rpx + self + bit, index);
        SetPixelRGBO(q, image->colormap + (ssize_t)index);
        q++;
        bit++;
      }
      rpy++;
    }
    if (!SyncAuthenticPixels(image, rc))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    q = QueueAuthenticPixels(image, 0, ch, image->columns, 1, rc);
    if ((PixelPacket *)NULL == q)
      break;
    rpx = GetAuthenticIndexQueue(image);
    self = 0;
    while (((ssize_t)image->columns - 1) > self) {
      index = ConstrainColormapIndex(image, (*rpy >> 6) & 0x3);
      SetPixelIndex(rpx + self, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      q++;
      index = ConstrainColormapIndex(image, (*rpy >> 4) & 0x3);
      SetPixelIndex(rpx + self, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      q++;
      index = ConstrainColormapIndex(image, (*rpy >> 2) & 0x3);
      SetPixelIndex(rpx + self, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      q++;
      index = ConstrainColormapIndex(image, (*rpy) & 0x3);
      SetPixelIndex(rpx + self + 1, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      rpy++;
      q++;
      self += 4;
    }
    if (0 != (image->columns % 4)) {
      index = ConstrainColormapIndex(image, (*rpy >> 6) & 0x3);
      SetPixelIndex(rpx + self, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      q++;
      if ((image->columns % 4) >= 1) {
        index = ConstrainColormapIndex(image, (*rpy >> 4) & 0x3);
        SetPixelIndex(rpx + self, index);
        SetPixelRGBO(q, image->colormap + (ssize_t)index);
        q++;
        if ((image->columns % 4) >= 2) {
          index = ConstrainColormapIndex(image, (*rpy >> 2) & 0x3);
          SetPixelIndex(rpx + self, index);
          SetPixelRGBO(q, image->colormap + (ssize_t)index);
          q++;
        }
      }
      rpy++;
    }
    if (MagickFalse == SyncAuthenticPixels(image, rc))
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    q = QueueAuthenticPixels(image, 0, ch, image->columns, 1, rc);
    if ((PixelPacket *)NULL == q)
      break;
    rpx = GetAuthenticIndexQueue(image);
    self = 0;
    while (self < ((ssize_t)image->columns - 1)) {
      index = ConstrainColormapIndex(image, (*rpy >> 4) & 0x0f);
      SetPixelIndex(rpx + self, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      q++;
      index = ConstrainColormapIndex(image, (*rpy) & 0x0f);
      SetPixelIndex(rpx + self + 1, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      rpy++;
      q++;
      self += 2;
    }
    if ((image->columns % 2) != 0) {
      index = ConstrainColormapIndex(image, (*rpy >> 4) & 0x0f);
      SetPixelIndex(rpx + self, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      rpy++;
      q++;
    }
    if (SyncAuthenticPixels(image, rc) == MagickFalse)
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    q = QueueAuthenticPixels(image, 0, ch, image->columns, 1, rc);
    if (q == (PixelPacket *)NULL)
      break;
    rpx = GetAuthenticIndexQueue(image);
    self = 0;
    while (self < (ssize_t)image->columns) {
      index = ConstrainColormapIndex(image, *rpy);
      SetPixelIndex(rpx + self, index);
      SetPixelRGBO(q, image->colormap + (ssize_t)index);
      rpy++;
      q++;
      self++;
    }
    if (SyncAuthenticPixels(image, rc) == MagickFalse)
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    q = QueueAuthenticPixels(image, 0, ch, image->columns, 1, rc);
    if ((PixelPacket *)NULL == q)
      break;
    for (self = 0; (ssize_t)image->columns > self; self++) {
      SetPixelRed(q, ScaleCharToQuantum(*rpy++));
      SetPixelGreen(q, ScaleCharToQuantum(*rpy++));
      SetPixelBlue(q, ScaleCharToQuantum(*rpy++));
      q++;
    }
    if (!SyncAuthenticPixels(image, rc))
      break;
    break;
  }
}