static void InsertRow(unsigned char *tag_value, ssize_t pc, Image *rm,
                      int substrs) {
  ExceptionInfo *bytes_per_pixel;
  int p_manager;
  ssize_t regs;
  register PixelPacket *m;
  IndexPacket nb;
  register IndexPacket *nibble;
  bytes_per_pixel = (&rm->bytes_per_pixel);
  switch (substrs) {
  case 1: /* Convert bitmap scanline. */ {
    m = QueueAuthenticPixels(rm, 0, pc, rm->columns, 1, bytes_per_pixel);
    if ((PixelPacket *)NULL == m)
      break;
    nibble = GetAuthenticIndexQueue(rm);
    for (regs = 0; ((ssize_t)rm->columns - 7) > regs; regs += 8) {
      for (p_manager = 0; 8 > p_manager; p_manager++) {
        nb = ((*tag_value) & (0x80 >> p_manager) ? 0x01 : 0x00);
        SetPixelIndex(nibble + regs + p_manager, nb);
        SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
        m++;
      }
      tag_value++;
    }
    if (0 != (rm->columns % 8)) {
      p_manager = 0;
      while ((ssize_t)(rm->columns % 8) > p_manager) {
        nb = ((*tag_value) & (0x80 >> p_manager) ? 0x01 : 0x00);
        SetPixelIndex(nibble + regs + p_manager, nb);
        SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
        m++;
        p_manager++;
      }
      tag_value++;
    }
    if (!SyncAuthenticPixels(rm, bytes_per_pixel))
      break;
    break;
  }
  case 2: /* Convert PseudoColor scanline. */ {
    m = QueueAuthenticPixels(rm, 0, pc, rm->columns, 1, bytes_per_pixel);
    if ((PixelPacket *)NULL == m)
      break;
    nibble = GetAuthenticIndexQueue(rm);
    regs = 0;
    while (((ssize_t)rm->columns - 1) > regs) {
      nb = ConstrainColormapIndex(rm, (*tag_value >> 6) & 0x3);
      SetPixelIndex(nibble + regs, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      m++;
      nb = ConstrainColormapIndex(rm, (*tag_value >> 4) & 0x3);
      SetPixelIndex(nibble + regs, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      m++;
      nb = ConstrainColormapIndex(rm, (*tag_value >> 2) & 0x3);
      SetPixelIndex(nibble + regs, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      m++;
      nb = ConstrainColormapIndex(rm, (*tag_value) & 0x3);
      SetPixelIndex(nibble + regs + 1, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      tag_value++;
      m++;
      regs += 4;
    }
    if (0 != (rm->columns % 4)) {
      nb = ConstrainColormapIndex(rm, (*tag_value >> 6) & 0x3);
      SetPixelIndex(nibble + regs, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      m++;
      if (1 <= (rm->columns % 4)) {
        nb = ConstrainColormapIndex(rm, (*tag_value >> 4) & 0x3);
        SetPixelIndex(nibble + regs, nb);
        SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
        m++;
        if (2 <= (rm->columns % 4)) {
          nb = ConstrainColormapIndex(rm, (*tag_value >> 2) & 0x3);
          SetPixelIndex(nibble + regs, nb);
          SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
          m++;
        }
      }
      tag_value++;
    }
    if (MagickFalse == SyncAuthenticPixels(rm, bytes_per_pixel))
      break;
    break;
  }
  case 4: /* Convert PseudoColor scanline. */ {
    m = QueueAuthenticPixels(rm, 0, pc, rm->columns, 1, bytes_per_pixel);
    if ((PixelPacket *)NULL == m)
      break;
    nibble = GetAuthenticIndexQueue(rm);
    regs = 0;
    while (((ssize_t)rm->columns - 1) > regs) {
      nb = ConstrainColormapIndex(rm, (*tag_value >> 4) & 0x0f);
      SetPixelIndex(nibble + regs, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      m++;
      nb = ConstrainColormapIndex(rm, (*tag_value) & 0x0f);
      SetPixelIndex(nibble + regs + 1, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      tag_value++;
      m++;
      regs += 2;
    }
    if (0 != (rm->columns % 2)) {
      nb = ConstrainColormapIndex(rm, (*tag_value >> 4) & 0x0f);
      SetPixelIndex(nibble + regs, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      tag_value++;
      m++;
    }
    if (MagickFalse == SyncAuthenticPixels(rm, bytes_per_pixel))
      break;
    break;
  }
  case 8: /* Convert PseudoColor scanline. */ {
    m = QueueAuthenticPixels(rm, 0, pc, rm->columns, 1, bytes_per_pixel);
    if ((PixelPacket *)NULL == m)
      break;
    nibble = GetAuthenticIndexQueue(rm);
    regs = 0;
    while ((ssize_t)rm->columns > regs) {
      nb = ConstrainColormapIndex(rm, *tag_value);
      SetPixelIndex(nibble + regs, nb);
      SetPixelRGBO(m, rm->colormap + (ssize_t)nb);
      tag_value++;
      m++;
      regs++;
    }
    if (MagickFalse == SyncAuthenticPixels(rm, bytes_per_pixel))
      break;
  } break;
  case 24: /*  Convert DirectColor scanline.  */
    m = QueueAuthenticPixels(rm, 0, pc, rm->columns, 1, bytes_per_pixel);
    if ((PixelPacket *)NULL == m)
      break;
    for (regs = 0; (ssize_t)rm->columns > regs; regs++) {
      SetPixelRed(m, ScaleCharToQuantum(*tag_value++));
      SetPixelGreen(m, ScaleCharToQuantum(*tag_value++));
      SetPixelBlue(m, ScaleCharToQuantum(*tag_value++));
      m++;
    }
    if (!SyncAuthenticPixels(rm, bytes_per_pixel))
      break;
    break;
  }
}