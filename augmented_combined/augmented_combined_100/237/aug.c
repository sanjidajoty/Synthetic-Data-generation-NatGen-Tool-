static void InsertRow(unsigned char *avpkt, ssize_t pb, Image *size,
                      int section) {
  ExceptionInfo *bits_per_pixel;
  int number;
  ssize_t m;
  register PixelPacket *n;
  IndexPacket self;
  register IndexPacket *byte;
  bits_per_pixel = (&size->bits_per_pixel);
  switch (section) {
  case 1: /* Convert bitmap scanline. */ {
    n = QueueAuthenticPixels(size, 0, pb, size->columns, 1, bits_per_pixel);
    if ((PixelPacket *)NULL == n)
      break;
    byte = GetAuthenticIndexQueue(size);
    for (m = 0; ((ssize_t)size->columns - 7) > m; m += 8) {
      for (number = 0; 8 > number; number++) {
        self = ((*avpkt) & (0x80 >> number) ? 0x01 : 0x00);
        SetPixelIndex(byte + m + number, self);
        SetPixelRGBO(n, size->colormap + (ssize_t)self);
        n++;
      }
      avpkt++;
    }
    if (0 != (size->columns % 8)) {
      number = 0;
      while ((ssize_t)(size->columns % 8) > number) {
        self = ((*avpkt) & (0x80 >> number) ? 0x01 : 0x00);
        SetPixelIndex(byte + m + number, self);
        SetPixelRGBO(n, size->colormap + (ssize_t)self);
        n++;
        number++;
      }
      avpkt++;
    }
    if (!SyncAuthenticPixels(size, bits_per_pixel))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    n = QueueAuthenticPixels(size, 0, pb, size->columns, 1, bits_per_pixel);
    if ((PixelPacket *)NULL == n)
      break;
    byte = GetAuthenticIndexQueue(size);
    m = 0;
    while (((ssize_t)size->columns - 1) > m) {
      self = ConstrainColormapIndex(size, (*avpkt >> 6) & 0x3);
      SetPixelIndex(byte + m, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      n++;
      self = ConstrainColormapIndex(size, (*avpkt >> 4) & 0x3);
      SetPixelIndex(byte + m, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      n++;
      self = ConstrainColormapIndex(size, (*avpkt >> 2) & 0x3);
      SetPixelIndex(byte + m, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      n++;
      self = ConstrainColormapIndex(size, (*avpkt) & 0x3);
      SetPixelIndex(byte + m + 1, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      avpkt++;
      n++;
      m += 2;
    }
    if (0 != (size->columns % 4)) {
      self = ConstrainColormapIndex(size, (*avpkt >> 6) & 0x3);
      SetPixelIndex(byte + m, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      n++;
      if (1 <= (size->columns % 4)) {
        self = ConstrainColormapIndex(size, (*avpkt >> 4) & 0x3);
        SetPixelIndex(byte + m, self);
        SetPixelRGBO(n, size->colormap + (ssize_t)self);
        n++;
        if (2 <= (size->columns % 4)) {
          self = ConstrainColormapIndex(size, (*avpkt >> 2) & 0x3);
          SetPixelIndex(byte + m, self);
          SetPixelRGBO(n, size->colormap + (ssize_t)self);
          n++;
        }
      }
      avpkt++;
    }
    if (MagickFalse == SyncAuthenticPixels(size, bits_per_pixel))
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    n = QueueAuthenticPixels(size, 0, pb, size->columns, 1, bits_per_pixel);
    if ((PixelPacket *)NULL == n)
      break;
    byte = GetAuthenticIndexQueue(size);
    m = 0;
    while (((ssize_t)size->columns - 1) > m) {
      self = ConstrainColormapIndex(size, (*avpkt >> 4) & 0x0f);
      SetPixelIndex(byte + m, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      n++;
      self = ConstrainColormapIndex(size, (*avpkt) & 0x0f);
      SetPixelIndex(byte + m + 1, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      avpkt++;
      n++;
      m += 2;
    }
    if (0 != (size->columns % 2)) {
      self = ConstrainColormapIndex(size, (*avpkt >> 4) & 0x0f);
      SetPixelIndex(byte + m, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      avpkt++;
      n++;
    }
    if (MagickFalse == SyncAuthenticPixels(size, bits_per_pixel))
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    n = QueueAuthenticPixels(size, 0, pb, size->columns, 1, bits_per_pixel);
    if ((PixelPacket *)NULL == n)
      break;
    byte = GetAuthenticIndexQueue(size);
    m = 0;
    while ((ssize_t)size->columns > m) {
      self = ConstrainColormapIndex(size, *avpkt);
      SetPixelIndex(byte + m, self);
      SetPixelRGBO(n, size->colormap + (ssize_t)self);
      avpkt++;
      n++;
      m++;
    }
    if (MagickFalse == SyncAuthenticPixels(size, bits_per_pixel))
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    n = QueueAuthenticPixels(size, 0, pb, size->columns, 1, bits_per_pixel);
    if ((PixelPacket *)NULL == n)
      break;
    for (m = 0; (ssize_t)size->columns > m; m++) {
      SetPixelRed(n, ScaleCharToQuantum(*avpkt++));
      SetPixelGreen(n, ScaleCharToQuantum(*avpkt++));
      SetPixelBlue(n, ScaleCharToQuantum(*avpkt++));
      n++;
    }
    if (!SyncAuthenticPixels(size, bits_per_pixel))
      break;
    break;
  }
}