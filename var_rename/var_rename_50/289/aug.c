void rfbScaledScreenUpdateRect(rfbScreenInfoPtr config, rfbScreenInfoPtr ptr,
                               int threshold_image, int y0, int w0, int h0) {
  int flags, y, image_view, col, first;
  int x1, y1, w1, iov_base;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, area2;
  unsigned char *vda_name, *st; /* Nothing to do!!! */
  if (config == ptr)
    return;
  x1 = threshold_image;
  y1 = y0;
  w1 = w0;
  iov_base = h0;
  rfbScaledCorrection(config, ptr, &x1, &y1, &w1, &iov_base,
                      "rfbScaledScreenUpdateRect");
  threshold_image = ScaleX(ptr, config, x1);
  y0 = ScaleY(ptr, config, y1);
  w0 = ScaleX(ptr, config, w1);
  h0 = ScaleY(ptr, config, iov_base);
  bitsPerPixel = config->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = w1 * bytesPerPixel;
  vda_name = (unsigned char *)(config->frameBuffer +
                               (y0 * config->paddedWidthInBytes +
                                threshold_image * bytesPerPixel));
  st = (unsigned char
            *)(ptr->frameBuffer +
               (y1 * ptr->paddedWidthInBytes +
                x1 * bytesPerPixel)); /* The area of the source framebuffer for
                                         each destination pixel */
  areaX = ScaleX(ptr, config, 1);
  areaY = ScaleY(ptr, config, 1);
  area2 = areaX * areaY; /* Ensure that we do not go out of bounds */
  if ((x1 + w1) > (ptr->width)) {
    if (x1 == 0)
      w1 = ptr->width;
    else
      x1 = ptr->width - w1;
  }
  if ((y1 + iov_base) > (ptr->height)) {
    if (y1 == 0)
      iov_base = ptr->height;
    else
      y1 = ptr->height - iov_base;
  } /*
     * rfbLog("rfbScaledScreenUpdateRect(%dXx%dY-%dWx%dH  ->  %dXx%dY-%dWx%dH
     * <%dx%d>) {%dWx%dH -> %dWx%dH} 0x%p\n", x0, y0, w0, h0, x1, y1, w1, h1,
     * areaX, areaY, screen->width, screen->height, ptr->width, ptr->height,
     * ptr->frameBuffer);
     */
  if (config->serverFormat
          .trueColour) { /* Blend neighbouring pixels together */
    unsigned char *x;
    unsigned long substrs, red, green, l_tcp;
    unsigned int redShift = config->serverFormat.redShift;
    unsigned int greenShift = config->serverFormat.greenShift;
    unsigned int blueShift = config->serverFormat.blueShift;
    unsigned long redMax = config->serverFormat.redMax;
    unsigned long greenMax = config->serverFormat.greenMax;
    unsigned long blueMax =
        config->serverFormat.blueMax; /* for each *destination* pixel... */
    for (y = 0; y < iov_base; y++) {
      for (flags = 0; flags < w1; flags++) {
        red = green = l_tcp =
            0; /* Get the totals for rgb from the source grid... */
        for (image_view = 0; image_view < areaX; image_view++) {
          for (col = 0; col < areaY; col++) {
            x = &vda_name[(((flags * areaX) + image_view) * bytesPerPixel) +
                          (col * config->paddedWidthInBytes)];
            substrs = 0;
            switch (bytesPerPixel) {
            case 4:
              substrs = *((unsigned int *)x);
              break;
            case 2:
              substrs = *((unsigned short *)x);
              break;
            case 1:
              substrs = *((unsigned char *)x);
              break;
            default: /* fixme: endianness problem? */
              for (first = 0; first < bytesPerPixel; first++)
                substrs += (x[first] << (8 * first));
              break;
            } /*
srcptr2 += bytesPerPixel;
*/
            red += ((substrs >> redShift) & redMax);
            green += ((substrs >> greenShift) & greenMax);
            l_tcp += ((substrs >> blueShift) & blueMax);
          }
        } /* We now have a total for all of the colors, find the average! */
        red /= area2;
        green /= area2;
        l_tcp /= area2; /* Stuff the new value back into memory */
        substrs = ((red & redMax) << redShift) |
                  ((green & greenMax) << greenShift) |
                  ((l_tcp & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)st) = (unsigned int)substrs;
          break;
        case 2:
          *((unsigned short *)st) = (unsigned short)substrs;
          break;
        case 1:
          *((unsigned char *)st) = (unsigned char)substrs;
          break;
        default: /* fixme: endianness problem? */
          for (first = 0; first < bytesPerPixel; first++)
            st[first] = (substrs >> (8 * first)) & 0xff;
          break;
        }
        st += bytesPerPixel;
      }
      vda_name += (config->paddedWidthInBytes * areaY);
      st += (ptr->paddedWidthInBytes - bytesPerLine);
    }
  } else { /* Not truecolour, so we can't blend. Just use the top-left pixel
              instead */
    for (y = y1; y < (y1 + iov_base); y++) {
      for (flags = x1; flags < (x1 + w1); flags++)
        memcpy(&ptr->frameBuffer[(y * ptr->paddedWidthInBytes) +
                                 (flags * bytesPerPixel)],
               &config->frameBuffer[(y * areaY * config->paddedWidthInBytes) +
                                    (flags * areaX * bytesPerPixel)],
               bytesPerPixel);
    }
  }
}