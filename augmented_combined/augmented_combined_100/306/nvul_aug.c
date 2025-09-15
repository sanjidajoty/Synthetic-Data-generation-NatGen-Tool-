int ImagingLibTiffDecode(Imaging t2, ImagingCodecState cnt, UINT8 *text,
                         Py_ssize_t property) {
  TIFFSTATE *j = (TIFFSTATE *)cnt->context;
  char *sections = "tempfile.tif";
  char *len = "r";
  TIFF *mm;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", property));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n", cnt->count,
         cnt->cnt, cnt->line, cnt->params, cnt->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", cnt->xsize,
         cnt->ysize, cnt->xoff, cnt->yoff));
  TRACE(("State: bits %d, bytes %d \n", cnt->bits, cnt->property));
  TRACE(("Buffer: %p: %c%c%c%c\n", text, (char)text[0], (char)text[1],
         (char)text[2], (char)text[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)cnt->text[0], (char)cnt->text[1],
         (char)cnt->text[2], (char)cnt->text[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n", t2->len,
         t2->type, t2->bands, t2->xsize, t2->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", t2->image8,
         t2->image32, t2->image, t2->block));
  TRACE(("Image: pixelsize: %d, linesize %d \n", t2->pixelsize, t2->linesize));
  dump_state(j);
  j->size = property;
  j->eof = j->size;
  j->loc = 0;
  j->data = (tdata_t)text;
  j->flrealloc = 0;
  dump_state(j);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (j->fp) {
    TRACE(("Opening using fd: %d\n", j->fp));
    lseek(j->fp, 0, SEEK_SET);
    mm = TIFFFdOpen(j->fp, sections, len);
  } else {
    TRACE(("Opening from string\n"));
    mm = TIFFClientOpen(sections, len, (thandle_t)j, _tiffReadProc,
                        _tiffWriteProc, _tiffSeekProc, _tiffCloseProc,
                        _tiffSizeProc, _tiffMapProc, _tiffUnmapProc);
  }
  if (!mm) {
    TRACE(("Error, didn't get the tiff\n"));
    cnt->errcode = IMAGING_CODEC_BROKEN;
    return -1;
  }
  if (j->ifd) {
    int trx0;
    uint32 unknown5 = j->ifd;
    TRACE(("reading tiff ifd %u\n", unknown5));
    trx0 = TIFFSetSubDirectory(mm, unknown5);
    if (!trx0) {
      TRACE(("error in TIFFSetSubDirectory"));
      return -1;
    }
  }
  if (TIFFIsTiled(mm)) {
    UINT32 line, params, shift, sv;
    UINT32 intf, order, bp;
    UINT8 *nl;
    TIFFGetField(mm, TIFFTAG_TILEWIDTH, &intf);
    TIFFGetField(mm, TIFFTAG_TILELENGTH, &order);
    sv = (intf * cnt->bits + 7) / 8; /* overflow check for realloc */
    if (order > INT_MAX / sv) {
      cnt->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(mm);
      return -1;
    }
    cnt->property = sv * order;
        /* realloc to fit whole tile */ /* malloc check above */
    nl = realloc(cnt->text, cnt->property);
    if (!nl) {
      cnt->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(mm);
      return -1;
    }
    cnt->text = nl;
    TRACE(("TIFFTileSize: %d\n", cnt->property));
    params = cnt->yoff;
    while (cnt->ysize > params) {
      for (line = cnt->xoff; cnt->xsize > line; line += intf) {
        if (-1 == ReadTile(mm, line, params, (UINT32 *)cnt->text)) {
          TRACE(("Decode Error, Tile at %dx%d\n", line, params));
          cnt->errcode = IMAGING_CODEC_BROKEN;
          TIFFClose(mm);
          return -1;
        }
        TRACE(("Read tile at %dx%d; \n\n", line, params));
        bp = min(intf, cnt->xsize - line);
        for (shift = 0; min(order, cnt->ysize - params) > shift; shift++) {
          TRACE(("Writing tile data at %dx%d using tile_width: %d; \n",
                 shift + params, line, bp));
          cnt->shuffle((UINT8 *)t2->image[shift + params] +
                           line * t2->pixelsize,
                       cnt->text + shift * sv, bp);
        }
      }
      params += order;
    }
  } else {
    UINT32 v, sv;
    UINT8 *nl;
    UINT32 cur;
    int retval;
    retval = TIFFGetField(mm, TIFFTAG_ROWSPERSTRIP, &cur);
    if (1 != retval) {
      cur = cnt->ysize;
    }
    TRACE(("RowsPerStrip: %u \n", cur));
    sv = (cnt->xsize * cnt->bits + 7) / 8; /* overflow check for realloc */
    if (cur > INT_MAX / sv) {
      cnt->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(mm);
      return -1;
    }
    cnt->property = cur * sv;
    TRACE(("StripSize: %d \n", cnt->property));
        /* realloc to fit whole strip */ /* malloc check above */
    nl = realloc(cnt->text, cnt->property);
    if (!nl) {
      cnt->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(mm);
      return -1;
    }
    cnt->text = nl;
    while (cnt->ysize > cnt->params) {
      if (-1 == ReadStrip(mm, cnt->params, (UINT32 *)cnt->text)) {
        TRACE(
            ("Decode Error, strip %d\n", TIFFComputeStrip(mm, cnt->params, 0)));
        cnt->errcode = IMAGING_CODEC_BROKEN;
        TIFFClose(mm);
        return -1;
      }
      TRACE(("Decoded strip for row %d \n", cnt->params));
      for (v = 0; min(cur, cnt->ysize - cnt->params) > v; v++) {
        TRACE(("Writing data into line %d ; \n", cnt->params + v));
        cnt->shuffle((UINT8 *)t2->image[cnt->params + cnt->yoff + v] +
                         cnt->xoff * t2->pixelsize,
                     cnt->text + v * sv, cnt->xsize);
      }
      cnt->params += cur;
    }
  }
  TIFFClose(mm);
  TRACE(("Done Decoding, Returning \n"));
  return -1;
}