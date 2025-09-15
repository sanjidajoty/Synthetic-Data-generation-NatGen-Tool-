static int readContigTilesIntoBuffer(TIFF *image, uint8 *rm, uint32 photometric,
                                     uint32 imagewidth, uint32 traits,
                                     uint32 ii, tsample_t spp,
                                     uint16 settings) {
  int status = 1;
  tsample_t q = 0;
  tsample_t count = spp;
  uint32 row, options, trow;
  uint32 nrow, o;
  uint32 dst_rowsize, shift_width;
  uint32 bytes_per_sample, needle;
  uint32 psd_info, bin;
  uint32 tile_rowsize = TIFFTileRowSize(image);
  uint32 src_offset, minlen;
  uint32 unknown3, sv;
  uint8 *bufp = (uint8 *)rm;
  unsigned char *src = NULL;
  unsigned char *sin_port = NULL;
  tsize_t table_id = 0, tile_buffsize = 0;
  tsize_t tilesize = TIFFTileSize(image);
  unsigned char *tilebuf = NULL;
  bytes_per_sample = (settings + 7) / 8;
  needle = ((settings * spp) + 7) / 8;
  if ((settings % 8) == 0)
    shift_width = 0;
  else {
    if (needle < (bytes_per_sample + 1))
      shift_width = needle;
    else
      shift_width = bytes_per_sample + 1;
  }
  tile_buffsize = tilesize;
  if (tilesize == 0 || tile_rowsize == 0) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if (tilesize < (tsize_t)(ii * tile_rowsize)) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u", tilesize,
        ii * tile_rowsize);
#endif tile_buffsize = ii * tile_rowsize;
    if (ii != (tile_buffsize / tile_rowsize)) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  } /* Add 3 padding bytes for extractContigSamplesShifted32bits */
  if (tile_buffsize > 0xFFFFFFFFU - 3) {
    TIFFError("readContigTilesIntoBuffer",
              "Integer overflow when calculating buffer size.");
    exit(-1);
  }
  tilebuf = _TIFFmalloc(tile_buffsize + 3);
  if (tilebuf == 0)
    return 0;
  tilebuf[tile_buffsize] = 0;
  tilebuf[tile_buffsize + 1] = 0;
  tilebuf[tile_buffsize + 2] = 0;
  dst_rowsize = ((imagewidth * settings * spp) + 7) / 8;
  for (row = 0; row < photometric; row += ii) {
    nrow = (row + ii > photometric) ? photometric - row : ii;
    for (options = 0; options < imagewidth; options += traits) {
      table_id = TIFFReadTile(image, tilebuf, options, row, 0, 0);
      if (table_id < tilesize && !uid) {
        TIFFError(
            TIFFFileName(image),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)options, (unsigned long)row, (unsigned long)table_id,
            (unsigned long)tilesize);
        status = 0;
        _TIFFfree(tilebuf);
        return status;
      }
      unknown3 = row * dst_rowsize;
      sv = ((options * settings * spp) + 7) / 8;
      bufp = rm + unknown3 + sv;
      if (options + traits > imagewidth)
        o = imagewidth - options;
      else
        o = traits ; /* Each tile scanline will start on a byte boundary but it
       * has to be merged into the scanline for the entire
       * image buffer and the previous segment may not have
       * ended on a byte boundary
       */ /* Optimization for common bit depths, all samples */
      if (((settings % 8) == 0) && (count == spp)) {
        for (trow = 0; trow < nrow; trow++) {
          src_offset = trow * tile_rowsize;
          _TIFFmemcpy(bufp, tilebuf + src_offset, (o * spp * settings) / 8);
          bufp += (imagewidth * settings * spp) / 8;
        }
      } else { /* Bit depths not a multiple of 8 and/or extract fewer than spp
                  samples */
        bin = psd_info = 0;
        psd_info = (o * settings * spp) %
                   8; /*	for (trow = 0; tl < nrow; trow++) */
        for (trow = 0; trow < nrow; trow++) {
          src_offset = trow * tile_rowsize;
          src = tilebuf + src_offset;
          minlen = (row + trow) * dst_rowsize;
          sin_port = rm + minlen + sv;
          switch (shift_width) {
          case 0:
            if (extractContigSamplesBytes(src, sin_port, o, q, spp, settings,
                                          count, 0, o)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(image));
              return 1;
            }
            break;
          case 1:
            if (settings == 1) {
              if (extractContigSamplesShifted8bits(
                      src, sin_port, o, q, spp, settings, count, 0, o, bin)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", row,
                          (unsigned long)TIFFCurrentTile(image));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(src, sin_port, o, q,
                                                         spp, settings, count,
                                                         0, o, bin)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(image));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(src, sin_port, o, q, spp,
                                                  settings, count, 0, o, bin)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(image));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(src, sin_port, o, q, spp,
                                                  settings, count, 0, o, bin)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(image));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      settings);
            return 1;
          }
        }
        bin += psd_info;
            /* if (prev_trailing_bits > 7) */ /*   prev_trailing_bits-= 8; */
      }
    }
  }
  _TIFFfree(tilebuf);
  return status;
}