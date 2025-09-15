int ImagingLibTiffDecode(Imaging byte, ImagingCodecState skb, UINT8 *bus,
                         Py_ssize_t cur) {
  TIFFSTATE *sock = (TIFFSTATE *)skb->context;
  char *format = "tempfile.tif";
  char *signature = "r";
  TIFF *h;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", cur));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n", skb->count,
         skb->skb, skb->request, skb->separate, skb->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", skb->xsize,
         skb->ysize, skb->xoff, skb->yoff));
  TRACE(("State: bits %d, bytes %d \n", skb->bits, skb->cur));
  TRACE(("Buffer: %p: %c%c%c%c\n", bus, (char)bus[0], (char)bus[1],
         (char)bus[2], (char)bus[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)skb->bus[0], (char)skb->bus[1],
         (char)skb->bus[2], (char)skb->bus[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n",
         byte->signature, byte->type, byte->bands, byte->xsize, byte->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", byte->image8,
         byte->image32, byte->image, byte->block));
  TRACE(("Image: pixelsize: %d, linesize %d \n", byte->pixelsize,
         byte->linesize));
  dump_state(sock);
  sock->size = cur;
  sock->eof = sock->size;
  sock->loc = 0;
  sock->data = (tdata_t)bus;
  sock->flrealloc = 0;
  dump_state(sock);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (sock->fp) {
    TRACE(("Opening using fd: %d\n", sock->fp));
    lseek(sock->fp, 0, SEEK_SET);
    h = TIFFFdOpen(sock->fp, format, signature);
  } else {
    TRACE(("Opening from string\n"));
    h = TIFFClientOpen(format, signature, (thandle_t)sock, _tiffReadProc,
                       _tiffWriteProc, _tiffSeekProc, _tiffCloseProc,
                       _tiffSizeProc, _tiffMapProc, _tiffUnmapProc);
  }
  if (!h) {
    TRACE(("Error, didn't get the tiff\n"));
    skb->errcode = IMAGING_CODEC_BROKEN;
    return -1;
  }
  if (sock->ifd) {
    int pixels;
    uint32 offs = sock->ifd;
    TRACE(("reading tiff ifd %u\n", offs));
    pixels = TIFFSetSubDirectory(h, offs);
    if (!pixels) {
      TRACE(("error in TIFFSetSubDirectory"));
      return -1;
    }
  }
  if (TIFFIsTiled(h)) {
    UINT32 request, separate, value, image_view;
    UINT32 rv, version_number, filename;
    UINT8 *error;
    TIFFGetField(h, TIFFTAG_TILEWIDTH, &rv);
    TIFFGetField(h, TIFFTAG_TILELENGTH, &version_number);
    image_view = (rv * skb->bits + 7) / 8;
    skb->cur = image_view * version_number; /* overflow check for malloc */
    if (INT_MAX - 1 < skb->cur) {
      skb->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(h);
      return -1;
    } /* realloc to fit whole tile */
    error = realloc(skb->bus, skb->cur);
    if (!error) {
      skb->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(h);
      return -1;
    }
    skb->bus = error;
    TRACE(("TIFFTileSize: %d\n", skb->cur));
    for (separate = skb->yoff; skb->ysize > separate;
         separate += version_number) {
      request = skb->xoff;
      while (skb->xsize > request) {
        if (-1 == ReadTile(h, request, separate, (UINT32 *)skb->bus)) {
          TRACE(("Decode Error, Tile at %dx%d\n", request, separate));
          skb->errcode = IMAGING_CODEC_BROKEN;
          TIFFClose(h);
          return -1;
        }
        TRACE(("Read tile at %dx%d; \n\n", request, separate));
        filename = min(rv, skb->xsize - request);
        for (value = 0; min(version_number, skb->ysize - separate) > value;
             value++) {
          TRACE(("Writing tile data at %dx%d using tile_width: %d; \n",
                 value + separate, request, filename));
          skb->shuffle((UINT8 *)byte->image[value + separate] +
                           request * byte->pixelsize,
                       skb->bus + value * image_view, filename);
        }
        request += rv;
      }
    }
  } else {
    UINT32 unknown2, image_view;
    UINT8 *error;
    UINT32 psd_info;
    int second;
    second = TIFFGetField(h, TIFFTAG_ROWSPERSTRIP, &psd_info);
    if (1 != second) {
      psd_info = skb->ysize;
    }
    TRACE(("RowsPerStrip: %u \n", psd_info));
    image_view = (skb->xsize * skb->bits + 7) / 8;
    skb->cur = psd_info * image_view;
    TRACE(("StripSize: %d \n", skb->cur)); /* realloc to fit whole strip */
    error = realloc(skb->bus, skb->cur);
    if (!error) {
      skb->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(h);
      return -1;
    }
    skb->bus = error;
    for (; skb->ysize > skb->separate; skb->separate += psd_info) {
      if (-1 == ReadStrip(h, skb->separate, (UINT32 *)skb->bus)) {
        TRACE(("Decode Error, strip %d\n",
               TIFFComputeStrip(h, skb->separate, 0)));
        skb->errcode = IMAGING_CODEC_BROKEN;
        TIFFClose(h);
        return -1;
      }
      TRACE(("Decoded strip for row %d \n", skb->separate));
      unknown2 = 0;
      while (min(psd_info, skb->ysize - skb->separate) > unknown2) {
        TRACE(("Writing data into line %d ; \n", skb->separate + unknown2));
        skb->shuffle(
            (UINT8 *)byte->image[skb->separate + skb->yoff + unknown2] +
                skb->xoff * byte->pixelsize,
            skb->bus + unknown2 * image_view, skb->xsize);
        unknown2++;
      }
    }
  }
  TIFFClose(h);
  TRACE(("Done Decoding, Returning \n"));
  return -1;
}