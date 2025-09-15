void rfbScaledScreenUpdateRect(rfbScreenInfoPtr screen, rfbScreenInfoPtr ptr,
                               int type, int y0, int trx0, int e_shnum) {
  int f, min_offset, rm, p_image, retval;
  int depth, y1, w1, a;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, area2;
  unsigned char *srcptr, *quantum_type;
  if (ptr == screen)
    return;
  depth = type;
  y1 = y0;
  w1 = trx0;
  a = e_shnum;
  rfbScaledCorrection(screen, ptr, &depth, &y1, &w1, &a,
                      "rfbScaledScreenUpdateRect");
  type = ScaleX(ptr, screen, depth);
  y0 = ScaleY(ptr, screen, y1);
  trx0 = ScaleX(ptr, screen, w1);
  e_shnum = ScaleY(ptr, screen, a);
  bitsPerPixel = screen->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = w1 * bytesPerPixel;
  srcptr =
      (unsigned char *)(screen->frameBuffer + (y0 * screen->paddedWidthInBytes +
                                               type * bytesPerPixel));
  quantum_type =
      (unsigned char *)(ptr->frameBuffer +
                        (y1 * ptr->paddedWidthInBytes + depth * bytesPerPixel));
  areaX = ScaleX(ptr, screen, 1);
  areaY = ScaleY(ptr, screen, 1);
  area2 = areaX * areaY;
  if ((ptr->width) < (depth + w1)) {
    if (0 != depth)
      depth = ptr->width - w1;
    else
      w1 = ptr->width;
  }
  if ((ptr->height) < (y1 + a)) {
    if (0 == y1)
      a = ptr->height;
    else
      y1 = ptr->height - a;
  }
  if (screen->serverFormat.trueColour) {
    unsigned char *srcptr2;
    unsigned long metadata, red, green, blue;
    unsigned int redShift = screen->serverFormat.redShift;
    unsigned int greenShift = screen->serverFormat.greenShift;
    unsigned int blueShift = screen->serverFormat.blueShift;
    unsigned long redMax = screen->serverFormat.redMax;
    unsigned long greenMax = screen->serverFormat.greenMax;
    unsigned long blueMax = screen->serverFormat.blueMax;
    min_offset = 0;
    while (a > min_offset) {
      for (f = 0; f < w1; f++) {
        red = green = blue = 0;
        for (rm = 0; rm < areaX; rm++) {
          for (p_image = 0; p_image < areaY; p_image++) {
            srcptr2 = &srcptr[(((f * areaX) + rm) * bytesPerPixel) +
                              (p_image * screen->paddedWidthInBytes)];
            metadata = 0;
            switch (bytesPerPixel) {
            case 4:
              metadata = *((unsigned int *)srcptr2);
              break;
            case 2:
              metadata = *((unsigned short *)srcptr2);
              break;
            case 1:
              metadata = *((unsigned char *)srcptr2);
              break;
            default:
              for (retval = 0; retval < bytesPerPixel; retval++)
                metadata += (srcptr2[retval] << (8 * retval));
              break;
            }
            red += ((metadata >> redShift) & redMax);
            green += ((metadata >> greenShift) & greenMax);
            blue += ((metadata >> blueShift) & blueMax);
          }
        }
        red /= area2;
        green /= area2;
        blue /= area2;
        metadata = ((red & redMax) << redShift) |
                   ((green & greenMax) << greenShift) |
                   ((blue & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)quantum_type) = (unsigned int)metadata;
          break;
        case 2:
          *((unsigned short *)quantum_type) = (unsigned short)metadata;
          break;
        case 1:
          *((unsigned char *)quantum_type) = (unsigned char)metadata;
          break;
        default:
          for (retval = 0; retval < bytesPerPixel; retval++)
            quantum_type[retval] = (metadata >> (8 * retval)) & 0xff;
          break;
        }
        quantum_type += bytesPerPixel;
      }
      srcptr += (screen->paddedWidthInBytes * areaY);
      quantum_type += (ptr->paddedWidthInBytes - bytesPerLine);
      min_offset++;
    }
  } else {
    for (min_offset = y1; (y1 + a) > min_offset; min_offset++) {
      for (f = depth; f < (depth + w1); f++)
        memcpy(&ptr->frameBuffer[(min_offset * ptr->paddedWidthInBytes) +
                                 (f * bytesPerPixel)],
               &screen->frameBuffer[(min_offset * areaY *
                                     screen->paddedWidthInBytes) +
                                    (f * areaX * bytesPerPixel)],
               bytesPerPixel);
    }
  }
}