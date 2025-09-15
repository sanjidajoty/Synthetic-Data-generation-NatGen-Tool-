void rfbScaledScreenUpdateRect(rfbScreenInfoPtr screen, rfbScreenInfoPtr height,
                               int rq_nvec, int y0, int indexes, int h0) {
  int x, y, old, ii, cid;
  int count, index, w1, h1;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, area2;
  unsigned char *logging, *s_len;
  if (height == screen)
    return;
  count = rq_nvec;
  index = y0;
  w1 = indexes;
  h1 = h0;
  rfbScaledCorrection(screen, height, &count, &index, &w1, &h1,
                      "rfbScaledScreenUpdateRect");
  rq_nvec = ScaleX(height, screen, count);
  y0 = ScaleY(height, screen, index);
  indexes = ScaleX(height, screen, w1);
  h0 = ScaleY(height, screen, h1);
  bitsPerPixel = screen->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = w1 * bytesPerPixel;
  logging =
      (unsigned char *)(screen->frameBuffer + (y0 * screen->paddedWidthInBytes +
                                               rq_nvec * bytesPerPixel));
  s_len = (unsigned char *)(height->frameBuffer +
                            (index * height->paddedWidthInBytes +
                             count * bytesPerPixel));
  areaX = ScaleX(height, screen, 1);
  areaY = ScaleY(height, screen, 1);
  area2 = areaX * areaY;
  if ((height->width) < (count + w1)) {
    if (0 != count)
      count = height->width - w1;
    else
      w1 = height->width;
  }
  if ((height->height) < (index + h1)) {
    if (0 == index)
      h1 = height->height;
    else
      index = height->height - h1;
  }
  if (screen->serverFormat.trueColour) {
    unsigned char *tv;
    unsigned long pixel_value, red, alpha, blue;
    unsigned int redShift = screen->serverFormat.redShift;
    unsigned int greenShift = screen->serverFormat.greenShift;
    unsigned int blueShift = screen->serverFormat.blueShift;
    unsigned long redMax = screen->serverFormat.redMax;
    unsigned long greenMax = screen->serverFormat.greenMax;
    unsigned long blueMax = screen->serverFormat.blueMax;
    y = 0;
    while (h1 > y) {
      for (x = 0; w1 > x; x++) {
        red = alpha = blue = 0;
        for (old = 0; old < areaX; old++) {
          for (ii = 0; ii < areaY; ii++) {
            tv = &logging[(((x * areaX) + old) * bytesPerPixel) +
                          (ii * screen->paddedWidthInBytes)];
            pixel_value = 0;
            switch (bytesPerPixel) {
            case 4:
              pixel_value = *((unsigned int *)tv);
              break;
            case 2:
              pixel_value = *((unsigned short *)tv);
              break;
            case 1:
              pixel_value = *((unsigned char *)tv);
              break;
            default:
              for (cid = 0; cid < bytesPerPixel; cid++)
                pixel_value += ((unsigned long)tv[cid] << (8 * cid));
              break;
            }
            red += ((pixel_value >> redShift) & redMax);
            alpha += ((pixel_value >> greenShift) & greenMax);
            blue += ((pixel_value >> blueShift) & blueMax);
          }
        }
        red /= area2;
        alpha /= area2;
        blue /= area2;
        pixel_value = ((red & redMax) << redShift) |
                      ((alpha & greenMax) << greenShift) |
                      ((blue & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)s_len) = (unsigned int)pixel_value;
          break;
        case 2:
          *((unsigned short *)s_len) = (unsigned short)pixel_value;
          break;
        case 1:
          *((unsigned char *)s_len) = (unsigned char)pixel_value;
          break;
        default:
          for (cid = 0; cid < bytesPerPixel; cid++)
            s_len[cid] = (pixel_value >> (8 * cid)) & 0xff;
          break;
        }
        s_len += bytesPerPixel;
      }
      logging += (screen->paddedWidthInBytes * areaY);
      s_len += (height->paddedWidthInBytes - bytesPerLine);
      y++;
    }
  } else {
    y = index;
    while (y < (index + h1)) {
      for (x = count; x < (count + w1); x++)
        memcpy(&height->frameBuffer[(y * height->paddedWidthInBytes) +
                                    (x * bytesPerPixel)],
               &screen->frameBuffer[(y * areaY * screen->paddedWidthInBytes) +
                                    (x * areaX * bytesPerPixel)],
               bytesPerPixel);
      y++;
    }
  }
}