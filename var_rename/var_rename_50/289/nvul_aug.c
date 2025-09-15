void rfbScaledScreenUpdateRect(rfbScreenInfoPtr screen, rfbScreenInfoPtr ptr,
                               int run, int y0, int node, int h0) {
  int x, req, w, addr, z;
  int pid, y1, w1, table_id;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, id;
  unsigned char *im, *tmp; /* Nothing to do!!! */
  if (screen == ptr)
    return;
  pid = run;
  y1 = y0;
  w1 = node;
  table_id = h0;
  rfbScaledCorrection(screen, ptr, &pid, &y1, &w1, &table_id,
                      "rfbScaledScreenUpdateRect");
  run = ScaleX(ptr, screen, pid);
  y0 = ScaleY(ptr, screen, y1);
  node = ScaleX(ptr, screen, w1);
  h0 = ScaleY(ptr, screen, table_id);
  bitsPerPixel = screen->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = w1 * bytesPerPixel;
  im =
      (unsigned char *)(screen->frameBuffer + (y0 * screen->paddedWidthInBytes +
                                               run * bytesPerPixel));
  tmp = (unsigned char
             *)(ptr->frameBuffer +
                (y1 * ptr->paddedWidthInBytes +
                 pid * bytesPerPixel)); /* The area of the source framebuffer
                                           for each destination pixel */
  areaX = ScaleX(ptr, screen, 1);
  areaY = ScaleY(ptr, screen, 1);
  id = areaX * areaY; /* Ensure that we do not go out of bounds */
  if ((pid + w1) > (ptr->width)) {
    if (pid == 0)
      w1 = ptr->width;
    else
      pid = ptr->width - w1;
  }
  if ((y1 + table_id) > (ptr->height)) {
    if (y1 == 0)
      table_id = ptr->height;
    else
      y1 = ptr->height - table_id;
  } /*
     * rfbLog("rfbScaledScreenUpdateRect(%dXx%dY-%dWx%dH  ->  %dXx%dY-%dWx%dH
     * <%dx%d>) {%dWx%dH -> %dWx%dH} 0x%p\n", x0, y0, w0, h0, x1, y1, w1, h1,
     * areaX, areaY, screen->width, screen->height, ptr->width, ptr->height,
     * ptr->frameBuffer);
     */
  if (screen->serverFormat
          .trueColour) { /* Blend neighbouring pixels together */
    unsigned char *srcptr2;
    unsigned long csum, red, offset, argv;
    unsigned int redShift = screen->serverFormat.redShift;
    unsigned int greenShift = screen->serverFormat.greenShift;
    unsigned int blueShift = screen->serverFormat.blueShift;
    unsigned long redMax = screen->serverFormat.redMax;
    unsigned long greenMax = screen->serverFormat.greenMax;
    unsigned long blueMax =
        screen->serverFormat.blueMax; /* for each *destination* pixel... */
    for (req = 0; req < table_id; req++) {
      for (x = 0; x < w1; x++) {
        red = offset = argv =
            0; /* Get the totals for rgb from the source grid... */
        for (w = 0; w < areaX; w++) {
          for (addr = 0; addr < areaY; addr++) {
            srcptr2 = &im[(((x * areaX) + w) * bytesPerPixel) +
                          (addr * screen->paddedWidthInBytes)];
            csum = 0;
            switch (bytesPerPixel) {
            case 4:
              csum = *((unsigned int *)srcptr2);
              break;
            case 2:
              csum = *((unsigned short *)srcptr2);
              break;
            case 1:
              csum = *((unsigned char *)srcptr2);
              break;
            default: /* fixme: endianness problem? */
              for (z = 0; z < bytesPerPixel; z++)
                csum += ((unsigned long)srcptr2[z] << (8 * z));
              break;
            } /*
srcptr2 += bytesPerPixel;
*/
            red += ((csum >> redShift) & redMax);
            offset += ((csum >> greenShift) & greenMax);
            argv += ((csum >> blueShift) & blueMax);
          }
        } /* We now have a total for all of the colors, find the average! */
        red /= id;
        offset /= id;
        argv /= id; /* Stuff the new value back into memory */
        csum = ((red & redMax) << redShift) |
               ((offset & greenMax) << greenShift) |
               ((argv & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)tmp) = (unsigned int)csum;
          break;
        case 2:
          *((unsigned short *)tmp) = (unsigned short)csum;
          break;
        case 1:
          *((unsigned char *)tmp) = (unsigned char)csum;
          break;
        default: /* fixme: endianness problem? */
          for (z = 0; z < bytesPerPixel; z++)
            tmp[z] = (csum >> (8 * z)) & 0xff;
          break;
        }
        tmp += bytesPerPixel;
      }
      im += (screen->paddedWidthInBytes * areaY);
      tmp += (ptr->paddedWidthInBytes - bytesPerLine);
    }
  } else { /* Not truecolour, so we can't blend. Just use the top-left pixel
              instead */
    for (req = y1; req < (y1 + table_id); req++) {
      for (x = pid; x < (pid + w1); x++)
        memcpy(&ptr->frameBuffer[(req * ptr->paddedWidthInBytes) +
                                 (x * bytesPerPixel)],
               &screen->frameBuffer[(req * areaY * screen->paddedWidthInBytes) +
                                    (x * areaX * bytesPerPixel)],
               bytesPerPixel);
    }
  }
}