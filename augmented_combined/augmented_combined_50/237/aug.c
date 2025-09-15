static void InsertRow(unsigned char *p, ssize_t y, Image *src_size, int sg) {
  ExceptionInfo *exception;
  int bit;
  ssize_t format;
  register PixelPacket *net;
  IndexPacket count;
  register IndexPacket *indexes;
  exception = (&src_size->exception);
  switch (sg) {
  case 1: /* Convert bitmap scanline. */ {
    net = QueueAuthenticPixels(src_size, 0, y, src_size->columns, 1, exception);
    if ((PixelPacket *)NULL == net)
      break;
    indexes = GetAuthenticIndexQueue(src_size);
    for (format = 0; ((ssize_t)src_size->columns - 7) > format; format += 8) {
      for (bit = 0; bit < 8; bit++) {
        count = ((*p) & (0x80 >> bit) ? 0x01 : 0x00);
        SetPixelIndex(indexes + format + bit, count);
        SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
        net++;
      }
      p++;
    }
    if (0 != (src_size->columns % 8)) {
      bit = 0;
      while (bit < (ssize_t)(src_size->columns % 8)) {
        count = ((*p) & (0x80 >> bit) ? 0x01 : 0x00);
        SetPixelIndex(indexes + format + bit, count);
        SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
        net++;
        bit++;
      }
      p++;
    }
    if (!SyncAuthenticPixels(src_size, exception))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    net = QueueAuthenticPixels(src_size, 0, y, src_size->columns, 1, exception);
    if ((PixelPacket *)NULL == net)
      break;
    indexes = GetAuthenticIndexQueue(src_size);
    format = 0;
    while (((ssize_t)src_size->columns - 1) > format) {
      count = ConstrainColormapIndex(src_size, (*p >> 6) & 0x3);
      SetPixelIndex(indexes + format, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      net++;
      count = ConstrainColormapIndex(src_size, (*p >> 4) & 0x3);
      SetPixelIndex(indexes + format, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      net++;
      count = ConstrainColormapIndex(src_size, (*p >> 2) & 0x3);
      SetPixelIndex(indexes + format, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      net++;
      count = ConstrainColormapIndex(src_size, (*p) & 0x3);
      SetPixelIndex(indexes + format + 1, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      p++;
      net++;
      format += 2;
    }
    if (0 != (src_size->columns % 4)) {
      count = ConstrainColormapIndex(src_size, (*p >> 6) & 0x3);
      SetPixelIndex(indexes + format, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      net++;
      if ((src_size->columns % 4) >= 1) {
        count = ConstrainColormapIndex(src_size, (*p >> 4) & 0x3);
        SetPixelIndex(indexes + format, count);
        SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
        net++;
        if ((src_size->columns % 4) >= 2) {
          count = ConstrainColormapIndex(src_size, (*p >> 2) & 0x3);
          SetPixelIndex(indexes + format, count);
          SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
          net++;
        }
      }
      p++;
    }
    if (MagickFalse == SyncAuthenticPixels(src_size, exception))
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    net = QueueAuthenticPixels(src_size, 0, y, src_size->columns, 1, exception);
    if ((PixelPacket *)NULL == net)
      break;
    indexes = GetAuthenticIndexQueue(src_size);
    format = 0;
    while (format < ((ssize_t)src_size->columns - 1)) {
      count = ConstrainColormapIndex(src_size, (*p >> 4) & 0x0f);
      SetPixelIndex(indexes + format, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      net++;
      count = ConstrainColormapIndex(src_size, (*p) & 0x0f);
      SetPixelIndex(indexes + format + 1, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      p++;
      net++;
      format += 2;
    }
    if ((src_size->columns % 2) != 0) {
      count = ConstrainColormapIndex(src_size, (*p >> 4) & 0x0f);
      SetPixelIndex(indexes + format, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      p++;
      net++;
    }
    if (SyncAuthenticPixels(src_size, exception) == MagickFalse)
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    net = QueueAuthenticPixels(src_size, 0, y, src_size->columns, 1, exception);
    if (net == (PixelPacket *)NULL)
      break;
    indexes = GetAuthenticIndexQueue(src_size);
    format = 0;
    while (format < (ssize_t)src_size->columns) {
      count = ConstrainColormapIndex(src_size, *p);
      SetPixelIndex(indexes + format, count);
      SetPixelRGBO(net, src_size->colormap + (ssize_t)count);
      p++;
      net++;
      format++;
    }
    if (SyncAuthenticPixels(src_size, exception) == MagickFalse)
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    net = QueueAuthenticPixels(src_size, 0, y, src_size->columns, 1, exception);
    if ((PixelPacket *)NULL == net)
      break;
    for (format = 0; (ssize_t)src_size->columns > format; format++) {
      SetPixelRed(net, ScaleCharToQuantum(*p++));
      SetPixelGreen(net, ScaleCharToQuantum(*p++));
      SetPixelBlue(net, ScaleCharToQuantum(*p++));
      net++;
    }
    if (!SyncAuthenticPixels(src_size, exception))
      break;
    break;
  }
}