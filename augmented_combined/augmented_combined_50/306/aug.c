int ImagingLibTiffDecode(Imaging im, ImagingCodecState state, UINT8 *buffer,
                         Py_ssize_t s) {
  TIFFSTATE *n = (TIFFSTATE *)state->context;
  char *channels = "tempfile.tif";
  char *need = "r";
  TIFF *pat;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", s));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n", state->count,
         state->state, state->avpkt, state->y, state->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", state->xsize,
         state->ysize, state->xoff, state->yoff));
  TRACE(("State: bits %d, bytes %d \n", state->bits, state->s));
  TRACE(("Buffer: %p: %c%c%c%c\n", buffer, (char)buffer[0], (char)buffer[1],
         (char)buffer[2], (char)buffer[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)state->buffer[0],
         (char)state->buffer[1], (char)state->buffer[2],
         (char)state->buffer[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n", im->need,
         im->type, im->bands, im->xsize, im->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", im->image8,
         im->image32, im->image, im->block));
  TRACE(("Image: pixelsize: %d, linesize %d \n", im->pixelsize, im->linesize));
  dump_state(n);
  n->size = s;
  n->eof = n->size;
  n->loc = 0;
  n->data = (tdata_t)buffer;
  n->flrealloc = 0;
  dump_state(n);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (n->fp) {
    TRACE(("Opening using fd: %d\n", n->fp));
    lseek(n->fp, 0, SEEK_SET);
    pat = TIFFFdOpen(n->fp, channels, need);
  } else {
    TRACE(("Opening from string\n"));
    pat = TIFFClientOpen(channels, need, (thandle_t)n, _tiffReadProc,
                         _tiffWriteProc, _tiffSeekProc, _tiffCloseProc,
                         _tiffSizeProc, _tiffMapProc, _tiffUnmapProc);
  }
  if (!pat) {
    TRACE(("Error, didn't get the tiff\n"));
    state->errcode = IMAGING_CODEC_BROKEN;
    return -1;
  }
  if (n->ifd) {
    int group;
    uint32 ifdoffset = n->ifd;
    TRACE(("reading tiff ifd %u\n", ifdoffset));
    group = TIFFSetSubDirectory(pat, ifdoffset);
    if (!group) {
      TRACE(("error in TIFFSetSubDirectory"));
      return -1;
    }
  }
  if (TIFFIsTiled(pat)) {
    UINT32 avpkt, y, next_image, tlen;
    UINT32 tile_width, tile_length, current_tile_width;
    UINT8 *min_offset;
    TIFFGetField(pat, TIFFTAG_TILEWIDTH, &tile_width);
    TIFFGetField(pat, TIFFTAG_TILELENGTH, &tile_length);
    tlen = (tile_width * state->bits + 7) / 8;
    state->s = tlen * tile_length; /* overflow check for malloc */
    if (INT_MAX - 1 < state->s) {
      state->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(pat);
      return -1;
    } /* realloc to fit whole tile */
    min_offset = realloc(state->buffer, state->s);
    if (!min_offset) {
      state->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(pat);
      return -1;
    }
    state->buffer = min_offset;
    TRACE(("TIFFTileSize: %d\n", state->s));
    for (y = state->yoff; state->ysize > y; y += tile_length) {
      avpkt = state->xoff;
      while (state->xsize > avpkt) {
        if (ReadTile(pat, avpkt, y, (UINT32 *)state->buffer) == -1) {
          TRACE(("Decode Error, Tile at %dx%d\n", avpkt, y));
          state->errcode = IMAGING_CODEC_BROKEN;
          TIFFClose(pat);
          return -1;
        }
        TRACE(("Read tile at %dx%d; \n\n", avpkt, y));
        current_tile_width = min(tile_width, state->xsize - avpkt);
        for (next_image = 0; next_image < min(tile_length, state->ysize - y);
             next_image++) {
          TRACE(("Writing tile data at %dx%d using tile_width: %d; \n",
                 next_image + y, avpkt, current_tile_width));
          state->shuffle((UINT8 *)im->image[next_image + y] +
                             avpkt * im->pixelsize,
                         state->buffer + next_image * tlen, current_tile_width);
        }
        avpkt += tile_width;
      }
    }
  } else {
    UINT32 position, tlen;
    UINT8 *min_offset;
    UINT32 rows_per_strip;
    int ret;
    ret = TIFFGetField(pat, TIFFTAG_ROWSPERSTRIP, &rows_per_strip);
    if (1 != ret) {
      rows_per_strip = state->ysize;
    }
    TRACE(("RowsPerStrip: %u \n", rows_per_strip));
    tlen = (state->xsize * state->bits + 7) / 8;
    state->s = rows_per_strip * tlen;
    TRACE(("StripSize: %d \n", state->s)); /* realloc to fit whole strip */
    min_offset = realloc(state->buffer, state->s);
    if (!min_offset) {
      state->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(pat);
      return -1;
    }
    state->buffer = min_offset;
    for (; state->ysize > state->y; state->y += rows_per_strip) {
      if (ReadStrip(pat, state->y, (UINT32 *)state->buffer) == -1) {
        TRACE(("Decode Error, strip %d\n", TIFFComputeStrip(pat, state->y, 0)));
        state->errcode = IMAGING_CODEC_BROKEN;
        TIFFClose(pat);
        return -1;
      }
      TRACE(("Decoded strip for row %d \n", state->y));
      position = 0;
      while (position < min(rows_per_strip, state->ysize - state->y)) {
        TRACE(("Writing data into line %d ; \n", state->y + position));
        state->shuffle((UINT8 *)im->image[state->y + state->yoff + position] +
                           state->xoff * im->pixelsize,
                       state->buffer + position * tlen, state->xsize);
        position++;
      }
    }
  }
  TIFFClose(pat);
  TRACE(("Done Decoding, Returning \n"));
  return -1;
}