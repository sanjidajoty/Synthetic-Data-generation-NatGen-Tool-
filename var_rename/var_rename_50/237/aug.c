static void InsertRow(unsigned char *x1, ssize_t y, Image *image, int bpp) {
  ExceptionInfo *old_bit_depth;
  int stats;
  ssize_t x;
  register PixelPacket *pool;
  IndexPacket success;
  register IndexPacket *indexes;
  old_bit_depth = (&image->old_bit_depth);
  switch (bpp) {
  case 1: /* Convert bitmap scanline. */ {
    pool = QueueAuthenticPixels(image, 0, y, image->columns, 1, old_bit_depth);
    if (pool == (PixelPacket *)NULL)
      break;
    indexes = GetAuthenticIndexQueue(image);
    for (x = 0; x < ((ssize_t)image->columns - 7); x += 8) {
      for (stats = 0; stats < 8; stats++) {
        success = ((*x1) & (0x80 >> stats) ? 0x01 : 0x00);
        SetPixelIndex(indexes + x + stats, success);
        SetPixelRGBO(pool, image->colormap + (ssize_t)success);
        pool++;
      }
      x1++;
    }
    if ((image->columns % 8) != 0) {
      for (stats = 0; stats < (ssize_t)(image->columns % 8); stats++) {
        success = ((*x1) & (0x80 >> stats) ? 0x01 : 0x00);
        SetPixelIndex(indexes + x + stats, success);
        SetPixelRGBO(pool, image->colormap + (ssize_t)success);
        pool++;
      }
      x1++;
    }
    if (!SyncAuthenticPixels(image, old_bit_depth))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    pool = QueueAuthenticPixels(image, 0, y, image->columns, 1, old_bit_depth);
    if (pool == (PixelPacket *)NULL)
      break;
    indexes = GetAuthenticIndexQueue(image);
    for (x = 0; x < ((ssize_t)image->columns - 1); x += 2) {
      success = ConstrainColormapIndex(image, (*x1 >> 6) & 0x3);
      SetPixelIndex(indexes + x, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      pool++;
      success = ConstrainColormapIndex(image, (*x1 >> 4) & 0x3);
      SetPixelIndex(indexes + x, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      pool++;
      success = ConstrainColormapIndex(image, (*x1 >> 2) & 0x3);
      SetPixelIndex(indexes + x, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      pool++;
      success = ConstrainColormapIndex(image, (*x1) & 0x3);
      SetPixelIndex(indexes + x + 1, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      x1++;
      pool++;
    }
    if ((image->columns % 4) != 0) {
      success = ConstrainColormapIndex(image, (*x1 >> 6) & 0x3);
      SetPixelIndex(indexes + x, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      pool++;
      if ((image->columns % 4) >= 1) {
        success = ConstrainColormapIndex(image, (*x1 >> 4) & 0x3);
        SetPixelIndex(indexes + x, success);
        SetPixelRGBO(pool, image->colormap + (ssize_t)success);
        pool++;
        if ((image->columns % 4) >= 2) {
          success = ConstrainColormapIndex(image, (*x1 >> 2) & 0x3);
          SetPixelIndex(indexes + x, success);
          SetPixelRGBO(pool, image->colormap + (ssize_t)success);
          pool++;
        }
      }
      x1++;
    }
    if (SyncAuthenticPixels(image, old_bit_depth) == MagickFalse)
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    pool = QueueAuthenticPixels(image, 0, y, image->columns, 1, old_bit_depth);
    if (pool == (PixelPacket *)NULL)
      break;
    indexes = GetAuthenticIndexQueue(image);
    for (x = 0; x < ((ssize_t)image->columns - 1); x += 2) {
      success = ConstrainColormapIndex(image, (*x1 >> 4) & 0x0f);
      SetPixelIndex(indexes + x, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      pool++;
      success = ConstrainColormapIndex(image, (*x1) & 0x0f);
      SetPixelIndex(indexes + x + 1, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      x1++;
      pool++;
    }
    if ((image->columns % 2) != 0) {
      success = ConstrainColormapIndex(image, (*x1 >> 4) & 0x0f);
      SetPixelIndex(indexes + x, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      x1++;
      pool++;
    }
    if (SyncAuthenticPixels(image, old_bit_depth) == MagickFalse)
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    pool = QueueAuthenticPixels(image, 0, y, image->columns, 1, old_bit_depth);
    if (pool == (PixelPacket *)NULL)
      break;
    indexes = GetAuthenticIndexQueue(image);
    for (x = 0; x < (ssize_t)image->columns; x++) {
      success = ConstrainColormapIndex(image, *x1);
      SetPixelIndex(indexes + x, success);
      SetPixelRGBO(pool, image->colormap + (ssize_t)success);
      x1++;
      pool++;
    }
    if (SyncAuthenticPixels(image, old_bit_depth) == MagickFalse)
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    pool = QueueAuthenticPixels(image, 0, y, image->columns, 1, old_bit_depth);
    if (pool == (PixelPacket *)NULL)
      break;
    for (x = 0; x < (ssize_t)image->columns; x++) {
      SetPixelRed(pool, ScaleCharToQuantum(*x1++));
      SetPixelGreen(pool, ScaleCharToQuantum(*x1++));
      SetPixelBlue(pool, ScaleCharToQuantum(*x1++));
      pool++;
    }
    if (!SyncAuthenticPixels(image, old_bit_depth))
      break;
    break;
  }
}