void rfbScaledScreenUpdateRect(rfbScreenInfoPtr idx, rfbScreenInfoPtr sp,
                               int source, int m, int status, int client) {
  int message, resp_buftype, rlvlno, cp, sym_count;
  int unknown4, class_name, name_len, proc;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, env;
  unsigned char *n, *first; /* Nothing to do!!! */
  if (idx == sp)
    return;
  unknown4 = source;
  class_name = m;
  name_len = status;
  proc = client;
  rfbScaledCorrection(idx, sp, &unknown4, &class_name, &name_len, &proc,
                      "rfbScaledScreenUpdateRect");
  source = ScaleX(sp, idx, unknown4);
  m = ScaleY(sp, idx, class_name);
  status = ScaleX(sp, idx, name_len);
  client = ScaleY(sp, idx, proc);
  bitsPerPixel = idx->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = name_len * bytesPerPixel;
  n = (unsigned char *)(idx->frameBuffer +
                        (m * idx->paddedWidthInBytes + source * bytesPerPixel));
  first =
      (unsigned char
           *)(sp->frameBuffer +
              (class_name * sp->paddedWidthInBytes +
               unknown4 * bytesPerPixel)); /* The area of the source framebuffer
                                              for each destination pixel */
  areaX = ScaleX(sp, idx, 1);
  areaY = ScaleY(sp, idx, 1);
  env = areaX * areaY; /* Ensure that we do not go out of bounds */
  if ((unknown4 + name_len) > (sp->width)) {
    if (unknown4 == 0)
      name_len = sp->width;
    else
      unknown4 = sp->width - name_len;
  }
  if ((class_name + proc) > (sp->height)) {
    if (class_name == 0)
      proc = sp->height;
    else
      class_name = sp->height - proc;
  }                                   /*
                                       * rfbLog("rfbScaledScreenUpdateRect(%dXx%dY-%dWx%dH  ->  %dXx%dY-%dWx%dH
                                       * <%dx%d>) {%dWx%dH -> %dWx%dH} 0x%p\n",                                   x0, y0, w0, h0, x1, y1, w1, h1,
                                       * areaX, areaY,                                   screen->width, screen->height, ptr->width, ptr->height,
                                       * ptr->frameBuffer);
                                       */
  if (idx->serverFormat.trueColour) { /* Blend neighbouring pixels together */
    unsigned char *table_id;
    unsigned long i, filename, dest, params;
    unsigned int redShift = idx->serverFormat.redShift;
    unsigned int greenShift = idx->serverFormat.greenShift;
    unsigned int blueShift = idx->serverFormat.blueShift;
    unsigned long redMax = idx->serverFormat.redMax;
    unsigned long greenMax = idx->serverFormat.greenMax;
    unsigned long blueMax =
        idx->serverFormat.blueMax; /* for each *destination* pixel... */
    for (resp_buftype = 0; resp_buftype < proc; resp_buftype++) {
      for (message = 0; message < name_len; message++) {
        filename = dest = params =
            0; /* Get the totals for rgb from the source grid... */
        for (rlvlno = 0; rlvlno < areaX; rlvlno++) {
          for (cp = 0; cp < areaY; cp++) {
            table_id = &n[(((message * areaX) + rlvlno) * bytesPerPixel) +
                          (cp * idx->paddedWidthInBytes)];
            i = 0;
            switch (bytesPerPixel) {
            case 4:
              i = *((unsigned int *)table_id);
              break;
            case 2:
              i = *((unsigned short *)table_id);
              break;
            case 1:
              i = *((unsigned char *)table_id);
              break;
            default: /* fixme: endianness problem? */
              for (sym_count = 0; sym_count < bytesPerPixel; sym_count++)
                i += ((unsigned long)table_id[sym_count] << (8 * sym_count));
              break;
            } /*
srcptr2 += bytesPerPixel;
*/
            filename += ((i >> redShift) & redMax);
            dest += ((i >> greenShift) & greenMax);
            params += ((i >> blueShift) & blueMax);
          }
        } /* We now have a total for all of the colors, find the average! */
        filename /= env;
        dest /= env;
        params /= env; /* Stuff the new value back into memory */
        i = ((filename & redMax) << redShift) |
            ((dest & greenMax) << greenShift) |
            ((params & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)first) = (unsigned int)i;
          break;
        case 2:
          *((unsigned short *)first) = (unsigned short)i;
          break;
        case 1:
          *((unsigned char *)first) = (unsigned char)i;
          break;
        default: /* fixme: endianness problem? */
          for (sym_count = 0; sym_count < bytesPerPixel; sym_count++)
            first[sym_count] = (i >> (8 * sym_count)) & 0xff;
          break;
        }
        first += bytesPerPixel;
      }
      n += (idx->paddedWidthInBytes * areaY);
      first += (sp->paddedWidthInBytes - bytesPerLine);
    }
  } else { /* Not truecolour, so we can't blend. Just use the top-left pixel
              instead */
    for (resp_buftype = class_name; resp_buftype < (class_name + proc);
         resp_buftype++) {
      for (message = unknown4; message < (unknown4 + name_len); message++)
        memcpy(
            &sp->frameBuffer[(resp_buftype * sp->paddedWidthInBytes) +
                             (message * bytesPerPixel)],
            &idx->frameBuffer[(resp_buftype * areaY * idx->paddedWidthInBytes) +
                              (message * areaX * bytesPerPixel)],
            bytesPerPixel);
    }
  }
}