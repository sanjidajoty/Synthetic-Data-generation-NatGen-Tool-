static int readContigTilesIntoBuffer(TIFF *rows, uint8 *buf, uint32 imagelength,
                                     uint32 oldval, uint32 prec, uint32 tl,
                                     tsample_t args, uint16 port) {
  int status = 1;
  tsample_t base = 0;
  tsample_t columns = args;
  uint32 tiff, col, trow;
  uint32 length, arg;
  uint32 rpx, shift_width;
  uint32 bytes_per_sample, bytes_per_pixel;
  uint32 name_len, rs;
  uint32 tile_rowsize = TIFFTileRowSize(rows);
  uint32 src_offset, dst_offset;
  uint32 row_offset, total_len;
  uint8 *bufp = (uint8 *)buf;
  unsigned char *src = NULL;
  unsigned char *a = NULL;
  tsize_t image_view = 0, tile_buffsize = 0;
  tsize_t tilesize = TIFFTileSize(rows);
  unsigned char *output = NULL;
  bytes_per_sample = (port + 7) / 8;
  bytes_per_pixel = ((port * args) + 7) / 8;
  if (0 != (port % 8)) {
    if (bytes_per_pixel >= (bytes_per_sample + 1))
      shift_width = bytes_per_sample + 1;
    else
      shift_width = bytes_per_pixel;
  } else
    shift_width = 0;
  tile_buffsize = tilesize;
  if (0 == tilesize || 0 == tile_rowsize) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if ((tsize_t)(tl * tile_rowsize) > tilesize) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u", tilesize,
        tl * tile_rowsize);
#endif tile_buffsize = tl * tile_rowsize;
    if ((tile_buffsize / tile_rowsize) != tl) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  }
  if (0xFFFFFFFFU - 3 < tile_buffsize) {
    TIFFError("readContigTilesIntoBuffer",
              "Integer overflow when calculating buffer size.");
    exit(-1);
  }
  output = _TIFFmalloc(tile_buffsize + 3);
  if (0 == output)
    return 0;
  output[tile_buffsize] = 0;
  output[tile_buffsize + 1] = 0;
  output[tile_buffsize + 2] = 0;
  rpx = ((oldval * port * args) + 7) / 8;
  for (tiff = 0; imagelength > tiff; tiff += tl) {
    length = (tiff + tl > imagelength) ? imagelength - tiff : tl;
    col = 0;
    while (oldval > col) {
      image_view = TIFFReadTile(rows, output, col, tiff, 0, 0);
      if (image_view < tilesize && !module) {
        TIFFError(
            TIFFFileName(rows),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)col, (unsigned long)tiff, (unsigned long)image_view,
            (unsigned long)tilesize);
        status = 0;
        _TIFFfree(output);
        return status;
      }
      row_offset = tiff * rpx;
      total_len = ((col * port * args) + 7) / 8;
      bufp = buf + row_offset + total_len;
      if (col + prec > oldval)
        arg = oldval - col;
      else
        arg = prec;
      if (((port % 8) == 0) && (columns == args)) {
        for (trow = 0; trow < length; trow++) {
          src_offset = trow * tile_rowsize;
          _TIFFmemcpy(bufp, output + src_offset, (arg * args * port) / 8);
          bufp += (oldval * port * args) / 8;
        }
      } else {
        rs = name_len = 0;
        name_len = (arg * port * args) % 8;
        for (trow = 0; trow < length; trow++) {
          src_offset = trow * tile_rowsize;
          src = output + src_offset;
          dst_offset = (tiff + trow) * rpx;
          a = buf + dst_offset + total_len;
          switch (shift_width) {
          case 0:
            if (extractContigSamplesBytes(src, a, arg, base, args, port,
                                          columns, 0, arg)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", tiff,
                        (unsigned long)TIFFCurrentTile(rows));
              return 1;
            }
            break;
          case 1:
            if (port == 1) {
              if (extractContigSamplesShifted8bits(src, a, arg, base, args,
                                                   port, columns, 0, arg, rs)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", tiff,
                          (unsigned long)TIFFCurrentTile(rows));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(src, a, arg, base,
                                                         args, port, columns, 0,
                                                         arg, rs)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", tiff,
                        (unsigned long)TIFFCurrentTile(rows));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(src, a, arg, base, args, port,
                                                  columns, 0, arg, rs)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", tiff,
                        (unsigned long)TIFFCurrentTile(rows));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(src, a, arg, base, args, port,
                                                  columns, 0, arg, rs)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", tiff,
                        (unsigned long)TIFFCurrentTile(rows));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      port);
            return 1;
          }
        }
        rs += name_len;
      }
      col += prec;
    }
  }
  _TIFFfree(output);
  return status;
}