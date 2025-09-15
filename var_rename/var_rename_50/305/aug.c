static int readContigTilesIntoBuffer(TIFF *in, uint8 *pool, uint32 imagelength,
                                     uint32 mean, uint32 token, uint32 bpp,
                                     tsample_t spp, uint16 regs) {
  int section = 1;
  tsample_t cur = 0;
  tsample_t val = spp;
  uint32 row, pixel_info, trow;
  uint32 sequence, sym_count;
  uint32 dst_rowsize, s;
  uint32 bytes_per_sample, bits;
  uint32 trailing_bits, prev_trailing_bits;
  uint32 size_offset = TIFFTileRowSize(in);
  uint32 src_offset, offsets;
  uint32 row_offset, col_offset;
  uint8 *bufp = (uint8 *)pool;
  unsigned char *t2 = NULL;
  unsigned char *dst = NULL;
  tsize_t a = 0, tile_buffsize = 0;
  tsize_t tilesize = TIFFTileSize(in);
  unsigned char *u = NULL;
  bytes_per_sample = (regs + 7) / 8;
  bits = ((regs * spp) + 7) / 8;
  if ((regs % 8) == 0)
    s = 0;
  else {
    if (bits < (bytes_per_sample + 1))
      s = bits;
    else
      s = bytes_per_sample + 1;
  }
  tile_buffsize = tilesize;
  if (tilesize == 0 || size_offset == 0) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if (tilesize < (tsize_t)(bpp * size_offset)) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u", tilesize,
        bpp * size_offset);
#endif tile_buffsize = bpp * size_offset;
    if (bpp != (tile_buffsize / size_offset)) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  }
  u = _TIFFmalloc(tile_buffsize);
  if (u == 0)
    return 0;
  dst_rowsize = ((mean * regs * spp) + 7) / 8;
  for (row = 0; row < imagelength; row += bpp) {
    sequence = (row + bpp > imagelength) ? imagelength - row : bpp;
    for (pixel_info = 0; pixel_info < mean; pixel_info += token) {
      a = TIFFReadTile(in, u, pixel_info, row, 0, 0);
      if (a < tilesize && !ignore) {
        TIFFError(
            TIFFFileName(in),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)pixel_info, (unsigned long)row, (unsigned long)a,
            (unsigned long)tilesize);
        section = 0;
        _TIFFfree(u);
        return section;
      }
      row_offset = row * dst_rowsize;
      col_offset = ((pixel_info * regs * spp) + 7) / 8;
      bufp = pool + row_offset + col_offset;
      if (pixel_info + token > mean)
        sym_count = mean - pixel_info;
      else
        sym_count = token ; /* Each tile scanline will start on a byte boundary but it
       * has to be merged into the scanline for the entire
       * image buffer and the previous segment may not have
       * ended on a byte boundary
       */ /* Optimization for common bit depths, all samples */
      if (((regs % 8) == 0) && (val == spp)) {
        for (trow = 0; trow < sequence; trow++) {
          src_offset = trow * size_offset;
          _TIFFmemcpy(bufp, u + src_offset, (sym_count * spp * regs) / 8);
          bufp += (mean * regs * spp) / 8;
        }
      } else { /* Bit depths not a multiple of 8 and/or extract fewer than spp
                  samples */
        prev_trailing_bits = trailing_bits = 0;
        trailing_bits = (sym_count * regs * spp) %
                        8; /*	for (trow = 0; tl < nrow; trow++) */
        for (trow = 0; trow < sequence; trow++) {
          src_offset = trow * size_offset;
          t2 = u + src_offset;
          offsets = (row + trow) * dst_rowsize;
          dst = pool + offsets + col_offset;
          switch (s) {
          case 0:
            if (extractContigSamplesBytes(t2, dst, sym_count, cur, spp, regs,
                                          val, 0, sym_count)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          case 1:
            if (regs == 1) {
              if (extractContigSamplesShifted8bits(t2, dst, sym_count, cur, spp,
                                                   regs, val, 0, sym_count,
                                                   prev_trailing_bits)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", row,
                          (unsigned long)TIFFCurrentTile(in));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(
                           t2, dst, sym_count, cur, spp, regs, val, 0,
                           sym_count, prev_trailing_bits)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(t2, dst, sym_count, cur, spp,
                                                  regs, val, 0, sym_count,
                                                  prev_trailing_bits)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(t2, dst, sym_count, cur, spp,
                                                  regs, val, 0, sym_count,
                                                  prev_trailing_bits)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", row,
                        (unsigned long)TIFFCurrentTile(in));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      regs);
            return 1;
          }
        }
        prev_trailing_bits += trailing_bits;
            /* if (prev_trailing_bits > 7) */ /*   prev_trailing_bits-= 8; */
      }
    }
  }
  _TIFFfree(u);
  return section;
}