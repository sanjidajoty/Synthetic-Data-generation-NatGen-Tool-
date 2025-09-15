void rfbScaledScreenUpdateRect(rfbScreenInfoPtr scanline,
                               rfbScreenInfoPtr host_call, int sin_port,
                               int need, int bin, int photometric) {
  int types_size, nr_pages, uc, cid, min;
  int sdb, bpp, opaque, verdef;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, uid;
  unsigned char *e_shnum, *pixel_value;
  if (host_call == scanline)
    return;
  sdb = sin_port;
  bpp = need;
  opaque = bin;
  verdef = photometric;
  rfbScaledCorrection(scanline, host_call, &sdb, &bpp, &opaque, &verdef,
                      "rfbScaledScreenUpdateRect");
  sin_port = ScaleX(host_call, scanline, sdb);
  need = ScaleY(host_call, scanline, bpp);
  bin = ScaleX(host_call, scanline, opaque);
  photometric = ScaleY(host_call, scanline, verdef);
  bitsPerPixel = scanline->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = opaque * bytesPerPixel;
  e_shnum = (unsigned char *)(scanline->frameBuffer +
                              (need * scanline->paddedWidthInBytes +
                               sin_port * bytesPerPixel));
  pixel_value = (unsigned char *)(host_call->frameBuffer +
                                  (bpp * host_call->paddedWidthInBytes +
                                   sdb * bytesPerPixel));
  areaX = ScaleX(host_call, scanline, 1);
  areaY = ScaleY(host_call, scanline, 1);
  uid = areaX * areaY;
  if ((host_call->width) < (sdb + opaque)) {
    if (0 != sdb)
      sdb = host_call->width - opaque;
    else
      opaque = host_call->width;
  }
  if ((host_call->height) < (bpp + verdef)) {
    if (0 != bpp)
      bpp = host_call->height - verdef;
    else
      verdef = host_call->height;
  }
  if (scanline->serverFormat.trueColour) {
    unsigned char *rc;
    unsigned long inode, idx, tv_sec, t;
    unsigned int redShift = scanline->serverFormat.redShift;
    unsigned int greenShift = scanline->serverFormat.greenShift;
    unsigned int blueShift = scanline->serverFormat.blueShift;
    unsigned long redMax = scanline->serverFormat.redMax;
    unsigned long greenMax = scanline->serverFormat.greenMax;
    unsigned long blueMax = scanline->serverFormat.blueMax;
    nr_pages = 0;
    while (verdef > nr_pages) {
      for (types_size = 0; opaque > types_size; types_size++) {
        idx = tv_sec = t = 0;
        for (uc = 0; areaX > uc; uc++) {
          for (cid = 0; areaY > cid; cid++) {
            rc = &e_shnum[(((types_size * areaX) + uc) * bytesPerPixel) +
                          (cid * scanline->paddedWidthInBytes)];
            inode = 0;
            switch (bytesPerPixel) {
            case 4:
              inode = *((unsigned int *)rc);
              break;
            case 2:
              inode = *((unsigned short *)rc);
              break;
            case 1:
              inode = *((unsigned char *)rc);
              break;
            default:
              for (min = 0; bytesPerPixel > min; min++)
                inode += (rc[min] << (8 * min));
              break;
            }
            idx += ((inode >> redShift) & redMax);
            tv_sec += ((inode >> greenShift) & greenMax);
            t += ((inode >> blueShift) & blueMax);
          }
        }
        idx /= uid;
        tv_sec /= uid;
        t /= uid;
        inode = ((idx & redMax) << redShift) |
                ((tv_sec & greenMax) << greenShift) |
                ((t & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)pixel_value) = (unsigned int)inode;
          break;
        case 2:
          *((unsigned short *)pixel_value) = (unsigned short)inode;
          break;
        case 1:
          *((unsigned char *)pixel_value) = (unsigned char)inode;
          break;
        default:
          for (min = 0; bytesPerPixel > min; min++)
            pixel_value[min] = (inode >> (8 * min)) & 0xff;
          break;
        }
        pixel_value += bytesPerPixel;
      }
      e_shnum += (scanline->paddedWidthInBytes * areaY);
      pixel_value += (host_call->paddedWidthInBytes - bytesPerLine);
      nr_pages++;
    }
  } else {
    for (nr_pages = bpp; (bpp + verdef) > nr_pages; nr_pages++) {
      for (types_size = sdb; (sdb + opaque) > types_size; types_size++)
        memcpy(
            &host_call->frameBuffer[(nr_pages * host_call->paddedWidthInBytes) +
                                    (types_size * bytesPerPixel)],
            &scanline->frameBuffer[(nr_pages * areaY *
                                    scanline->paddedWidthInBytes) +
                                   (types_size * areaX * bytesPerPixel)],
            bytesPerPixel);
    }
  }
}