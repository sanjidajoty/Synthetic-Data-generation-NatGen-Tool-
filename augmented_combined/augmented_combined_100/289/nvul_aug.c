void rfbScaledScreenUpdateRect(rfbScreenInfoPtr override, rfbScreenInfoPtr scan,
                               int offsets, int frame, int next_out,
                               int property) {
  int start, output, tv_sec, owner, iov_base;
  int klinux_errno, pchg, x1, endp;
  int bitsPerPixel, bytesPerPixel, bytesPerLine, areaX, areaY, progress;
  unsigned char *types_size, *port;
  if (scan == override)
    return;
  klinux_errno = offsets;
  pchg = frame;
  x1 = next_out;
  endp = property;
  rfbScaledCorrection(override, scan, &klinux_errno, &pchg, &x1, &endp,
                      "rfbScaledScreenUpdateRect");
  offsets = ScaleX(scan, override, klinux_errno);
  frame = ScaleY(scan, override, pchg);
  next_out = ScaleX(scan, override, x1);
  property = ScaleY(scan, override, endp);
  bitsPerPixel = override->bitsPerPixel;
  bytesPerPixel = bitsPerPixel / 8;
  bytesPerLine = x1 * bytesPerPixel;
  types_size = (unsigned char *)(override->frameBuffer +
                                 (frame * override->paddedWidthInBytes +
                                  offsets * bytesPerPixel));
  port =
      (unsigned char *)(scan->frameBuffer + (pchg * scan->paddedWidthInBytes +
                                             klinux_errno * bytesPerPixel));
  areaX = ScaleX(scan, override, 1);
  areaY = ScaleY(scan, override, 1);
  progress = areaX * areaY;
  if ((scan->width) < (klinux_errno + x1)) {
    if (0 != klinux_errno)
      klinux_errno = scan->width - x1;
    else
      x1 = scan->width;
  }
  if ((scan->height) < (pchg + endp)) {
    if (0 != pchg)
      pchg = scan->height - endp;
    else
      endp = scan->height;
  }
  if (override->serverFormat.trueColour) {
    unsigned char *header;
    unsigned long properties, alpha, resp_buftype, opcode;
    unsigned int redShift = override->serverFormat.redShift;
    unsigned int greenShift = override->serverFormat.greenShift;
    unsigned int blueShift = override->serverFormat.blueShift;
    unsigned long redMax = override->serverFormat.redMax;
    unsigned long greenMax = override->serverFormat.greenMax;
    unsigned long blueMax = override->serverFormat.blueMax;
    output = 0;
    while (endp > output) {
      for (start = 0; x1 > start; start++) {
        alpha = resp_buftype = opcode = 0;
        for (tv_sec = 0; areaX > tv_sec; tv_sec++) {
          for (owner = 0; areaY > owner; owner++) {
            header = &types_size[(((start * areaX) + tv_sec) * bytesPerPixel) +
                                 (owner * override->paddedWidthInBytes)];
            properties = 0;
            switch (bytesPerPixel) {
            case 4:
              properties = *((unsigned int *)header);
              break;
            case 2:
              properties = *((unsigned short *)header);
              break;
            case 1:
              properties = *((unsigned char *)header);
              break;
            default:
              for (iov_base = 0; bytesPerPixel > iov_base; iov_base++)
                properties +=
                    ((unsigned long)header[iov_base] << (8 * iov_base));
              break;
            }
            alpha += ((properties >> redShift) & redMax);
            resp_buftype += ((properties >> greenShift) & greenMax);
            opcode += ((properties >> blueShift) & blueMax);
          }
        }
        alpha /= progress;
        resp_buftype /= progress;
        opcode /= progress;
        properties = ((alpha & redMax) << redShift) |
                     ((resp_buftype & greenMax) << greenShift) |
                     ((opcode & blueMax) << blueShift);
        switch (bytesPerPixel) {
        case 4:
          *((unsigned int *)port) = (unsigned int)properties;
          break;
        case 2:
          *((unsigned short *)port) = (unsigned short)properties;
          break;
        case 1:
          *((unsigned char *)port) = (unsigned char)properties;
          break;
        default:
          for (iov_base = 0; bytesPerPixel > iov_base; iov_base++)
            port[iov_base] = (properties >> (8 * iov_base)) & 0xff;
          break;
        }
        port += bytesPerPixel;
      }
      types_size += (override->paddedWidthInBytes * areaY);
      port += (scan->paddedWidthInBytes - bytesPerLine);
      output++;
    }
  } else {
    output = pchg;
    while ((pchg + endp) > output) {
      for (start = klinux_errno; (klinux_errno + x1) > start; start++)
        memcpy(
            &scan->frameBuffer[(output * scan->paddedWidthInBytes) +
                               (start * bytesPerPixel)],
            &override
                 ->frameBuffer[(output * areaY * override->paddedWidthInBytes) +
                               (start * areaX * bytesPerPixel)],
            bytesPerPixel);
      output++;
    }
  }
}