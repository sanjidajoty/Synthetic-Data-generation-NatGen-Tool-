void rfbScaledScreenUpdateRect(rfbScreenInfoPtr node,
                               rfbScreenInfoPtr clone_info, int position,
                               int rq_iov, int l_tcp, int size_t) {
  int mean, sym_count, sock, types_size, off;
  int rsp_iov, sdb_parent, af, cnt;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, zfree;
  unsigned char *out_len, *uint32_t; /* Nothing to do!!! */
  if (node == clone_info)
    return;
  rsp_iov = position;
  sdb_parent = rq_iov;
  af = l_tcp;
  cnt = size_t;
  rfbScaledCorrection(node, clone_info, &rsp_iov, &sdb_parent, &af, &cnt,
                      "rfbScaledScreenUpdateRect");
  position = ScaleX(clone_info, node, rsp_iov);
  rq_iov = ScaleY(clone_info, node, sdb_parent);
  l_tcp = ScaleX(clone_info, node, af);
  size_t = ScaleY(clone_info, node, cnt);
  bitsPerPixel = node->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = af * bytesPerPixel;
  out_len =
      (unsigned char *)(node->frameBuffer + (rq_iov * node->paddedWidthInBytes +
                                             position * bytesPerPixel));
  uint32_t =
      (unsigned char
           *)(clone_info->frameBuffer +
              (sdb_parent * clone_info->paddedWidthInBytes +
               rsp_iov * bytesPerPixel)); /* The area of the source framebuffer
                                             for each destination pixel */
  areaX = ScaleX(clone_info, node, 1);
  areaY = ScaleY(clone_info, node, 1);
  zfree = areaX * areaY; /* Ensure that we do not go out of bounds */
  if ((rsp_iov + af) > (clone_info->width)) {
    if (rsp_iov == 0)
      af = clone_info->width;
    else
      rsp_iov = clone_info->width - af;
  }
  if ((sdb_parent + cnt) > (clone_info->height)) {
    if (sdb_parent == 0)
      cnt = clone_info->height;
    else
      sdb_parent = clone_info->height - cnt;
  }                                    /*
                                        * rfbLog("rfbScaledScreenUpdateRect(%dXx%dY-%dWx%dH  ->  %dXx%dY-%dWx%dH
                                        * <%dx%d>) {%dWx%dH -> %dWx%dH} 0x%p\n",                                    x0, y0, w0, h0, x1, y1, w1, h1,
                                        * areaX, areaY,                                    screen->width, screen->height, ptr->width, ptr->height,
                                        * ptr->frameBuffer);
                                        */
  if (node->serverFormat.trueColour) { /* Blend neighbouring pixels together */
    unsigned char *iov_base;
    unsigned long needle, pool, group, sbuf;
    unsigned int redShift = node->serverFormat.redShift;
    unsigned int greenShift = node->serverFormat.greenShift;
    unsigned int blueShift = node->serverFormat.blueShift;
    unsigned long redMax = node->serverFormat.redMax;
    unsigned long greenMax = node->serverFormat.greenMax;
    unsigned long blueMax =
        node->serverFormat.blueMax; /* for each *destination* pixel... */
    for (sym_count = 0; sym_count < cnt; sym_count++) {
      for (mean = 0; mean < af; mean++) {
        pool = group = sbuf =
            0; /* Get the totals for rgb from the source grid... */
        for (sock = 0; sock < areaX; sock++) {
          for (types_size = 0; types_size < areaY; types_size++) {
            iov_base = &out_len[(((mean * areaX) + sock) * bytesPerPixel) +
                                (types_size * node->paddedWidthInBytes)];
            needle = 0;
            switch (bytesPerPixel) {
            case 4:
              needle = *((unsigned int *)iov_base);
              break;
            case 2:
              needle = *((unsigned short *)iov_base);
              break;
            case 1:
              needle = *((unsigned char *)iov_base);
              break;
            default: /* fixme: endianness problem? */
              for (off = 0; off < bytesPerPixel; off++)
                needle += (iov_base[off] << (8 * off));
              break;
            } /*
srcptr2 += bytesPerPixel;
*/
            pool += ((needle >> redShift) & redMax);
            group += ((needle >> greenShift) & greenMax);
            sbuf += ((needle >> blueShift) & blueMax);
          }
        } /* We now have a total for all of the colors, find the average! */
        pool /= zfree;
        group /= zfree;
        sbuf /= zfree; /* Stuff the new value back into memory */
        needle = ((pool & redMax) << redShift) |
                 ((group & greenMax) << greenShift) |
                 ((sbuf & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)uint32_t) = (unsigned int)needle;
          break;
        case 2:
          *((unsigned short *)uint32_t) = (unsigned short)needle;
          break;
        case 1:
          *((unsigned char *)uint32_t) = (unsigned char)needle;
          break;
        default: /* fixme: endianness problem? */
          for (off = 0; off < bytesPerPixel; off++)
            uint32_t[off] = (needle >> (8 * off)) & 0xff;
          break;
        }
        uint32_t += bytesPerPixel;
      }
      out_len += (node->paddedWidthInBytes * areaY);
      uint32_t += (clone_info->paddedWidthInBytes - bytesPerLine);
    }
  } else { /* Not truecolour, so we can't blend. Just use the top-left pixel
              instead */
    for (sym_count = sdb_parent; sym_count < (sdb_parent + cnt); sym_count++) {
      for (mean = rsp_iov; mean < (rsp_iov + af); mean++)
        memcpy(
            &clone_info
                 ->frameBuffer[(sym_count * clone_info->paddedWidthInBytes) +
                               (mean * bytesPerPixel)],
            &node->frameBuffer[(sym_count * areaY * node->paddedWidthInBytes) +
                               (mean * areaX * bytesPerPixel)],
            bytesPerPixel);
    }
  }
}