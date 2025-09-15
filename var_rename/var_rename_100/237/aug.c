static void InsertRow(unsigned char *try0, ssize_t e, Image *tmp2, int rsp) {
  ExceptionInfo *user_nodemask;
  int tmp;
  ssize_t avail_in;
  register PixelPacket *priv;
  IndexPacket rotated_image;
  register IndexPacket *depth;
  user_nodemask = (&tmp2->user_nodemask);
  switch (rsp) {
  case 1: /* Convert bitmap scanline. */ {
    priv = QueueAuthenticPixels(tmp2, 0, e, tmp2->columns, 1, user_nodemask);
    if (priv == (PixelPacket *)NULL)
      break;
    depth = GetAuthenticIndexQueue(tmp2);
    for (avail_in = 0; avail_in < ((ssize_t)tmp2->columns - 7); avail_in += 8) {
      for (tmp = 0; tmp < 8; tmp++) {
        rotated_image = ((*try0) & (0x80 >> tmp) ? 0x01 : 0x00);
        SetPixelIndex(depth + avail_in + tmp, rotated_image);
        SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
        priv++;
      }
      try0++;
    }
    if ((tmp2->columns % 8) != 0) {
      for (tmp = 0; tmp < (ssize_t)(tmp2->columns % 8); tmp++) {
        rotated_image = ((*try0) & (0x80 >> tmp) ? 0x01 : 0x00);
        SetPixelIndex(depth + avail_in + tmp, rotated_image);
        SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
        priv++;
      }
      try0++;
    }
    if (!SyncAuthenticPixels(tmp2, user_nodemask))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    priv = QueueAuthenticPixels(tmp2, 0, e, tmp2->columns, 1, user_nodemask);
    if (priv == (PixelPacket *)NULL)
      break;
    depth = GetAuthenticIndexQueue(tmp2);
    for (avail_in = 0; avail_in < ((ssize_t)tmp2->columns - 1); avail_in += 2) {
      rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 6) & 0x3);
      SetPixelIndex(depth + avail_in, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      priv++;
      rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 4) & 0x3);
      SetPixelIndex(depth + avail_in, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      priv++;
      rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 2) & 0x3);
      SetPixelIndex(depth + avail_in, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      priv++;
      rotated_image = ConstrainColormapIndex(tmp2, (*try0) & 0x3);
      SetPixelIndex(depth + avail_in + 1, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      try0++;
      priv++;
    }
    if ((tmp2->columns % 4) != 0) {
      rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 6) & 0x3);
      SetPixelIndex(depth + avail_in, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      priv++;
      if ((tmp2->columns % 4) >= 1) {
        rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 4) & 0x3);
        SetPixelIndex(depth + avail_in, rotated_image);
        SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
        priv++;
        if ((tmp2->columns % 4) >= 2) {
          rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 2) & 0x3);
          SetPixelIndex(depth + avail_in, rotated_image);
          SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
          priv++;
        }
      }
      try0++;
    }
    if (SyncAuthenticPixels(tmp2, user_nodemask) == MagickFalse)
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    priv = QueueAuthenticPixels(tmp2, 0, e, tmp2->columns, 1, user_nodemask);
    if (priv == (PixelPacket *)NULL)
      break;
    depth = GetAuthenticIndexQueue(tmp2);
    for (avail_in = 0; avail_in < ((ssize_t)tmp2->columns - 1); avail_in += 2) {
      rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 4) & 0x0f);
      SetPixelIndex(depth + avail_in, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      priv++;
      rotated_image = ConstrainColormapIndex(tmp2, (*try0) & 0x0f);
      SetPixelIndex(depth + avail_in + 1, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      try0++;
      priv++;
    }
    if ((tmp2->columns % 2) != 0) {
      rotated_image = ConstrainColormapIndex(tmp2, (*try0 >> 4) & 0x0f);
      SetPixelIndex(depth + avail_in, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      try0++;
      priv++;
    }
    if (SyncAuthenticPixels(tmp2, user_nodemask) == MagickFalse)
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    priv = QueueAuthenticPixels(tmp2, 0, e, tmp2->columns, 1, user_nodemask);
    if (priv == (PixelPacket *)NULL)
      break;
    depth = GetAuthenticIndexQueue(tmp2);
    for (avail_in = 0; avail_in < (ssize_t)tmp2->columns; avail_in++) {
      rotated_image = ConstrainColormapIndex(tmp2, *try0);
      SetPixelIndex(depth + avail_in, rotated_image);
      SetPixelRGBO(priv, tmp2->colormap + (ssize_t)rotated_image);
      try0++;
      priv++;
    }
    if (SyncAuthenticPixels(tmp2, user_nodemask) == MagickFalse)
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    priv = QueueAuthenticPixels(tmp2, 0, e, tmp2->columns, 1, user_nodemask);
    if (priv == (PixelPacket *)NULL)
      break;
    for (avail_in = 0; avail_in < (ssize_t)tmp2->columns; avail_in++) {
      SetPixelRed(priv, ScaleCharToQuantum(*try0++));
      SetPixelGreen(priv, ScaleCharToQuantum(*try0++));
      SetPixelBlue(priv, ScaleCharToQuantum(*try0++));
      priv++;
    }
    if (!SyncAuthenticPixels(tmp2, user_nodemask))
      break;
    break;
  }
}