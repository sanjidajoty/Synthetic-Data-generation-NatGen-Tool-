static void InsertRow(unsigned char *scale, ssize_t server, Image *buff,
                      int t) {
  ExceptionInfo *ssl;
  int sv;
  ssize_t diff;
  register PixelPacket *bytes_per_pixel;
  IndexPacket sockfd;
  register IndexPacket *msg;
  ssl = (&buff->ssl);
  switch (t) {
  case 1: /* Convert bitmap scanline. */ {
    bytes_per_pixel =
        QueueAuthenticPixels(buff, 0, server, buff->columns, 1, ssl);
    if (bytes_per_pixel == (PixelPacket *)NULL)
      break;
    msg = GetAuthenticIndexQueue(buff);
    for (diff = 0; diff < ((ssize_t)buff->columns - 7); diff += 8) {
      for (sv = 0; sv < 8; sv++) {
        sockfd = ((*scale) & (0x80 >> sv) ? 0x01 : 0x00);
        SetPixelIndex(msg + diff + sv, sockfd);
        SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
        bytes_per_pixel++;
      }
      scale++;
    }
    if ((buff->columns % 8) != 0) {
      for (sv = 0; sv < (ssize_t)(buff->columns % 8); sv++) {
        sockfd = ((*scale) & (0x80 >> sv) ? 0x01 : 0x00);
        SetPixelIndex(msg + diff + sv, sockfd);
        SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
        bytes_per_pixel++;
      }
      scale++;
    }
    if (!SyncAuthenticPixels(buff, ssl))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    bytes_per_pixel =
        QueueAuthenticPixels(buff, 0, server, buff->columns, 1, ssl);
    if (bytes_per_pixel == (PixelPacket *)NULL)
      break;
    msg = GetAuthenticIndexQueue(buff);
    for (diff = 0; diff < ((ssize_t)buff->columns - 1); diff += 4) {
      sockfd = ConstrainColormapIndex(buff, (*scale >> 6) & 0x3);
      SetPixelIndex(msg + diff, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      bytes_per_pixel++;
      sockfd = ConstrainColormapIndex(buff, (*scale >> 4) & 0x3);
      SetPixelIndex(msg + diff, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      bytes_per_pixel++;
      sockfd = ConstrainColormapIndex(buff, (*scale >> 2) & 0x3);
      SetPixelIndex(msg + diff, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      bytes_per_pixel++;
      sockfd = ConstrainColormapIndex(buff, (*scale) & 0x3);
      SetPixelIndex(msg + diff + 1, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      scale++;
      bytes_per_pixel++;
    }
    if ((buff->columns % 4) != 0) {
      sockfd = ConstrainColormapIndex(buff, (*scale >> 6) & 0x3);
      SetPixelIndex(msg + diff, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      bytes_per_pixel++;
      if ((buff->columns % 4) >= 1) {
        sockfd = ConstrainColormapIndex(buff, (*scale >> 4) & 0x3);
        SetPixelIndex(msg + diff, sockfd);
        SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
        bytes_per_pixel++;
        if ((buff->columns % 4) >= 2) {
          sockfd = ConstrainColormapIndex(buff, (*scale >> 2) & 0x3);
          SetPixelIndex(msg + diff, sockfd);
          SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
          bytes_per_pixel++;
        }
      }
      scale++;
    }
    if (SyncAuthenticPixels(buff, ssl) == MagickFalse)
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    bytes_per_pixel =
        QueueAuthenticPixels(buff, 0, server, buff->columns, 1, ssl);
    if (bytes_per_pixel == (PixelPacket *)NULL)
      break;
    msg = GetAuthenticIndexQueue(buff);
    for (diff = 0; diff < ((ssize_t)buff->columns - 1); diff += 2) {
      sockfd = ConstrainColormapIndex(buff, (*scale >> 4) & 0x0f);
      SetPixelIndex(msg + diff, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      bytes_per_pixel++;
      sockfd = ConstrainColormapIndex(buff, (*scale) & 0x0f);
      SetPixelIndex(msg + diff + 1, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      scale++;
      bytes_per_pixel++;
    }
    if ((buff->columns % 2) != 0) {
      sockfd = ConstrainColormapIndex(buff, (*scale >> 4) & 0x0f);
      SetPixelIndex(msg + diff, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      scale++;
      bytes_per_pixel++;
    }
    if (SyncAuthenticPixels(buff, ssl) == MagickFalse)
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    bytes_per_pixel =
        QueueAuthenticPixels(buff, 0, server, buff->columns, 1, ssl);
    if (bytes_per_pixel == (PixelPacket *)NULL)
      break;
    msg = GetAuthenticIndexQueue(buff);
    for (diff = 0; diff < (ssize_t)buff->columns; diff++) {
      sockfd = ConstrainColormapIndex(buff, *scale);
      SetPixelIndex(msg + diff, sockfd);
      SetPixelRGBO(bytes_per_pixel, buff->colormap + (ssize_t)sockfd);
      scale++;
      bytes_per_pixel++;
    }
    if (SyncAuthenticPixels(buff, ssl) == MagickFalse)
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    bytes_per_pixel =
        QueueAuthenticPixels(buff, 0, server, buff->columns, 1, ssl);
    if (bytes_per_pixel == (PixelPacket *)NULL)
      break;
    for (diff = 0; diff < (ssize_t)buff->columns; diff++) {
      SetPixelRed(bytes_per_pixel, ScaleCharToQuantum(*scale++));
      SetPixelGreen(bytes_per_pixel, ScaleCharToQuantum(*scale++));
      SetPixelBlue(bytes_per_pixel, ScaleCharToQuantum(*scale++));
      bytes_per_pixel++;
    }
    if (!SyncAuthenticPixels(buff, ssl))
      break;
    break;
  }
}