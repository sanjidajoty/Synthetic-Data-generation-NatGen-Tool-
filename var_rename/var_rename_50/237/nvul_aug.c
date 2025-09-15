static void InsertRow(unsigned char *p, ssize_t y, Image *node, int quantum) {
  ExceptionInfo *exception;
  int compno;
  ssize_t x;
  register PixelPacket *q;
  IndexPacket sb;
  register IndexPacket *u;
  exception = (&node->exception);
  switch (quantum) {
  case 1: /* Convert bitmap scanline. */ {
    q = QueueAuthenticPixels(node, 0, y, node->columns, 1, exception);
    if (q == (PixelPacket *)NULL)
      break;
    u = GetAuthenticIndexQueue(node);
    for (x = 0; x < ((ssize_t)node->columns - 7); x += 8) {
      for (compno = 0; compno < 8; compno++) {
        sb = ((*p) & (0x80 >> compno) ? 0x01 : 0x00);
        SetPixelIndex(u + x + compno, sb);
        SetPixelRGBO(q, node->colormap + (ssize_t)sb);
        q++;
      }
      p++;
    }
    if ((node->columns % 8) != 0) {
      for (compno = 0; compno < (ssize_t)(node->columns % 8); compno++) {
        sb = ((*p) & (0x80 >> compno) ? 0x01 : 0x00);
        SetPixelIndex(u + x + compno, sb);
        SetPixelRGBO(q, node->colormap + (ssize_t)sb);
        q++;
      }
      p++;
    }
    if (!SyncAuthenticPixels(node, exception))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    q = QueueAuthenticPixels(node, 0, y, node->columns, 1, exception);
    if (q == (PixelPacket *)NULL)
      break;
    u = GetAuthenticIndexQueue(node);
    for (x = 0; x < ((ssize_t)node->columns - 1); x += 4) {
      sb = ConstrainColormapIndex(node, (*p >> 6) & 0x3);
      SetPixelIndex(u + x, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      q++;
      sb = ConstrainColormapIndex(node, (*p >> 4) & 0x3);
      SetPixelIndex(u + x, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      q++;
      sb = ConstrainColormapIndex(node, (*p >> 2) & 0x3);
      SetPixelIndex(u + x, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      q++;
      sb = ConstrainColormapIndex(node, (*p) & 0x3);
      SetPixelIndex(u + x + 1, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      p++;
      q++;
    }
    if ((node->columns % 4) != 0) {
      sb = ConstrainColormapIndex(node, (*p >> 6) & 0x3);
      SetPixelIndex(u + x, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      q++;
      if ((node->columns % 4) >= 1) {
        sb = ConstrainColormapIndex(node, (*p >> 4) & 0x3);
        SetPixelIndex(u + x, sb);
        SetPixelRGBO(q, node->colormap + (ssize_t)sb);
        q++;
        if ((node->columns % 4) >= 2) {
          sb = ConstrainColormapIndex(node, (*p >> 2) & 0x3);
          SetPixelIndex(u + x, sb);
          SetPixelRGBO(q, node->colormap + (ssize_t)sb);
          q++;
        }
      }
      p++;
    }
    if (SyncAuthenticPixels(node, exception) == MagickFalse)
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    q = QueueAuthenticPixels(node, 0, y, node->columns, 1, exception);
    if (q == (PixelPacket *)NULL)
      break;
    u = GetAuthenticIndexQueue(node);
    for (x = 0; x < ((ssize_t)node->columns - 1); x += 2) {
      sb = ConstrainColormapIndex(node, (*p >> 4) & 0x0f);
      SetPixelIndex(u + x, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      q++;
      sb = ConstrainColormapIndex(node, (*p) & 0x0f);
      SetPixelIndex(u + x + 1, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      p++;
      q++;
    }
    if ((node->columns % 2) != 0) {
      sb = ConstrainColormapIndex(node, (*p >> 4) & 0x0f);
      SetPixelIndex(u + x, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      p++;
      q++;
    }
    if (SyncAuthenticPixels(node, exception) == MagickFalse)
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    q = QueueAuthenticPixels(node, 0, y, node->columns, 1, exception);
    if (q == (PixelPacket *)NULL)
      break;
    u = GetAuthenticIndexQueue(node);
    for (x = 0; x < (ssize_t)node->columns; x++) {
      sb = ConstrainColormapIndex(node, *p);
      SetPixelIndex(u + x, sb);
      SetPixelRGBO(q, node->colormap + (ssize_t)sb);
      p++;
      q++;
    }
    if (SyncAuthenticPixels(node, exception) == MagickFalse)
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    q = QueueAuthenticPixels(node, 0, y, node->columns, 1, exception);
    if (q == (PixelPacket *)NULL)
      break;
    for (x = 0; x < (ssize_t)node->columns; x++) {
      SetPixelRed(q, ScaleCharToQuantum(*p++));
      SetPixelGreen(q, ScaleCharToQuantum(*p++));
      SetPixelBlue(q, ScaleCharToQuantum(*p++));
      q++;
    }
    if (!SyncAuthenticPixels(node, exception))
      break;
    break;
  }
}