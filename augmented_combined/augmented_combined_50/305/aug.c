static int readContigTilesIntoBuffer(TIFF *in, uint8 *intf, uint32 imagelength,
                                     uint32 si, uint32 sym, uint32 tl,
                                     tsample_t p_image, uint16 bps) {
  int packet = 1;
  tsample_t gamma = 0;
  tsample_t count = p_image;
  uint32 arg, col, o;
  uint32 errno, proceed;
  uint32 pair, shift_width;
  uint32 bytes_per_sample, bytes_per_pixel;
  uint32 trailing_bits, prev_trailing_bits;
  uint32 tile_rowsize = TIFFTileRowSize(in);
  uint32 src_offset, dst_offset;
  uint32 field, prefix;
  uint8 *format = (uint8 *)intf;
  unsigned char *pchg = NULL;
  unsigned char *dst = NULL;
  tsize_t ci = 0, tile_buffsize = 0;
  tsize_t nibble = TIFFTileSize(in);
  unsigned char *tilebuf = NULL;
  bytes_per_sample = (bps + 7) / 8;
  bytes_per_pixel = ((bps * p_image) + 7) / 8;
  if (0 != (bps % 8)) {
    if ((bytes_per_sample + 1) <= bytes_per_pixel)
      shift_width = bytes_per_sample + 1;
    else
      shift_width = bytes_per_pixel;
  } else
    shift_width = 0;
  tile_buffsize = nibble;
  if (0 == nibble || 0 == tile_rowsize) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if ((tsize_t)(tl * tile_rowsize) > nibble) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u", nibble,
        tl * tile_rowsize);
#endif tile_buffsize = tl * tile_rowsize;
    if ((tile_buffsize / tile_rowsize) != tl) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  }
  tilebuf = _TIFFmalloc(tile_buffsize);
  if (0 == tilebuf)
    return 0;
  pair = ((si * bps * p_image) + 7) / 8;
  for (arg = 0; imagelength > arg; arg += tl) {
    errno = (arg + tl > imagelength) ? imagelength - arg : tl;
    for (col = 0; si > col; col += sym) {
      ci = TIFFReadTile(in, tilebuf, col, arg, 0, 0);
      if (ci < nibble && !token) {
        TIFFError(
            TIFFFileName(in),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)col, (unsigned long)arg, (unsigned long)ci,
            (unsigned long)nibble);
        packet = 0;
        _TIFFfree(tilebuf);
        return packet;
      }
      field = arg * pair;
      prefix = ((col * bps * p_image) + 7) / 8;
      format = intf + field + prefix;
      if (col + sym > si)
        proceed = si - col;
      else
        proceed = sym;
      if (((bps % 8) == 0) && (count == p_image)) {
        o = 0;
        while (o < errno) {
          src_offset = o * tile_rowsize;
          _TIFFmemcpy(format, tilebuf + src_offset,
                      (proceed * p_image * bps) / 8);
          format += (si * bps * p_image) / 8;
          o++;
        }
      } else {
        prev_trailing_bits = trailing_bits = 0;
        trailing_bits = (proceed * bps * p_image) % 8;
        o = 0;
        while (o < errno) {
          src_offset = o * tile_rowsize;
          pchg = tilebuf + src_offset;
          dst_offset = (arg + o) * pair;
          dst = intf + dst_offset + prefix;
          switch (shift_width) {
          case 0:
            if (extractContigSamplesBytes(pchg, dst, proceed, gamma, p_image,
                                          bps, count, 0, proceed)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", arg,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          case 1:
            if (bps == 1) {
              if (extractContigSamplesShifted8bits(
                      pchg, dst, proceed, gamma, p_image, bps, count, 0,
                      proceed, prev_trailing_bits)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", arg,
                          (unsigned long)TIFFCurrentTile(in));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(
                           pchg, dst, proceed, gamma, p_image, bps, count, 0,
                           proceed, prev_trailing_bits)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", arg,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(
                    pchg, dst, proceed, gamma, p_image, bps, count, 0, proceed,
                    prev_trailing_bits)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", arg,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(
                    pchg, dst, proceed, gamma, p_image, bps, count, 0, proceed,
                    prev_trailing_bits)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", arg,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      bps);
            return 1;
          }
          o++;
        }
        prev_trailing_bits += trailing_bits;
      }
    }
  }
  _TIFFfree(tilebuf);
  return packet;
}