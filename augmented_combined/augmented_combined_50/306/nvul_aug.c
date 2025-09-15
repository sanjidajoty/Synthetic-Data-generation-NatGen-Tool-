int ImagingLibTiffDecode(Imaging need, ImagingCodecState state, UINT8 *prcvind,
                         Py_ssize_t len) {
  TIFFSTATE *image2 = (TIFFSTATE *)state->context;
  char *bytes_per_pixel = "tempfile.tif";
  char *mode = "r";
  TIFF *tile_width;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", len));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n", state->count,
         state->state, state->pkt, state->channel, state->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", state->xsize,
         state->ysize, state->xoff, state->yoff));
  TRACE(("State: bits %d, bytes %d \n", state->bits, state->len));
  TRACE(("Buffer: %p: %c%c%c%c\n", prcvind, (char)prcvind[0], (char)prcvind[1],
         (char)prcvind[2], (char)prcvind[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)state->prcvind[0],
         (char)state->prcvind[1], (char)state->prcvind[2],
         (char)state->prcvind[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n",
         need->mode, need->type, need->bands, need->xsize, need->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", need->image8,
         need->image32, need->image, need->block));
  TRACE(("Image: pixelsize: %d, linesize %d \n", need->pixelsize,
         need->linesize));
  dump_state(image2);
  image2->size = len;
  image2->eof = image2->size;
  image2->loc = 0;
  image2->data = (tdata_t)prcvind;
  image2->flrealloc = 0;
  dump_state(image2);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (image2->fp) {
    TRACE(("Opening using fd: %d\n", image2->fp));
    lseek(image2->fp, 0, SEEK_SET);
    tile_width = TIFFFdOpen(image2->fp, bytes_per_pixel, mode);
  } else {
    TRACE(("Opening from string\n"));
    tile_width =
        TIFFClientOpen(bytes_per_pixel, mode, (thandle_t)image2, _tiffReadProc,
                       _tiffWriteProc, _tiffSeekProc, _tiffCloseProc,
                       _tiffSizeProc, _tiffMapProc, _tiffUnmapProc);
  }
  if (!tile_width) {
    TRACE(("Error, didn't get the tiff\n"));
    state->errcode = IMAGING_CODEC_BROKEN;
    return -1;
  }
  if (image2->ifd) {
    int rv;
    uint32 ifdoffset = image2->ifd;
    TRACE(("reading tiff ifd %u\n", ifdoffset));
    rv = TIFFSetSubDirectory(tile_width, ifdoffset);
    if (!rv) {
      TRACE(("error in TIFFSetSubDirectory"));
      return -1;
    }
  }
  if (TIFFIsTiled(tile_width)) {
    UINT32 pkt, channel, tile_y, row_byte_size;
    UINT32 tile_width, tile_length, current_tile_width;
    UINT8 *new_data;
    TIFFGetField(tile_width, TIFFTAG_TILEWIDTH, &tile_width);
    TIFFGetField(tile_width, TIFFTAG_TILELENGTH, &tile_length);
    row_byte_size =
        (tile_width * state->bits + 7) / 8; /* overflow check for realloc */
    if (tile_length > INT_MAX / row_byte_size) {
      state->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(tile_width);
      return -1;
    }
    state->len = row_byte_size * tile_length;
        /* realloc to fit whole tile */ /* malloc check above */
    new_data = realloc(state->prcvind, state->len);
    if (!new_data) {
      state->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(tile_width);
      return -1;
    }
    state->prcvind = new_data;
    TRACE(("TIFFTileSize: %d\n", state->len));
    channel = state->yoff;
    while (state->ysize > channel) {
      for (pkt = state->xoff; state->xsize > pkt; pkt += tile_width) {
        if (ReadTile(tile_width, pkt, channel, (UINT32 *)state->prcvind) ==
            -1) {
          TRACE(("Decode Error, Tile at %dx%d\n", pkt, channel));
          state->errcode = IMAGING_CODEC_BROKEN;
          TIFFClose(tile_width);
          return -1;
        }
        TRACE(("Read tile at %dx%d; \n\n", pkt, channel));
        current_tile_width = min(tile_width, state->xsize - pkt);
        for (tile_y = 0; tile_y < min(tile_length, state->ysize - channel);
             tile_y++) {
          TRACE(("Writing tile data at %dx%d using tile_width: %d; \n",
                 tile_y + channel, pkt, current_tile_width));
          state->shuffle(
              (UINT8 *)need->image[tile_y + channel] + pkt * need->pixelsize,
              state->prcvind + tile_y * row_byte_size, current_tile_width);
        }
      }
      channel += tile_length;
    }
  } else {
    UINT32 desc, row_byte_size;
    UINT8 *new_data;
    UINT32 sdb;
    int shdr;
    shdr = TIFFGetField(tile_width, TIFFTAG_ROWSPERSTRIP, &sdb);
    if (1 != shdr) {
      sdb = state->ysize;
    }
    TRACE(("RowsPerStrip: %u \n", sdb));
    row_byte_size =
        (state->xsize * state->bits + 7) / 8; /* overflow check for realloc */
    if (sdb > INT_MAX / row_byte_size) {
      state->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(tile_width);
      return -1;
    }
    state->len = sdb * row_byte_size;
    TRACE(("StripSize: %d \n", state->len));
        /* realloc to fit whole strip */ /* malloc check above */
    new_data = realloc(state->prcvind, state->len);
    if (!new_data) {
      state->errcode = IMAGING_CODEC_MEMORY;
      TIFFClose(tile_width);
      return -1;
    }
    state->prcvind = new_data;
    while (state->channel < state->ysize) {
      if (ReadStrip(tile_width, state->channel, (UINT32 *)state->prcvind) ==
          -1) {
        TRACE(("Decode Error, strip %d\n",
               TIFFComputeStrip(tile_width, state->channel, 0)));
        state->errcode = IMAGING_CODEC_BROKEN;
        TIFFClose(tile_width);
        return -1;
      }
      TRACE(("Decoded strip for row %d \n", state->channel));
      for (desc = 0; desc < min(sdb, state->ysize - state->channel); desc++) {
        TRACE(("Writing data into line %d ; \n", state->channel + desc));
        state->shuffle(
            (UINT8 *)need->image[state->channel + state->yoff + desc] +
                state->xoff * need->pixelsize,
            state->prcvind + desc * row_byte_size, state->xsize);
      }
      state->channel += sdb;
    }
  }
  TIFFClose(tile_width);
  TRACE(("Done Decoding, Returning \n"));
  return -1;
}