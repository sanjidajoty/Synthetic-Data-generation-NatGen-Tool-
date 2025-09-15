static int readContigTilesIntoBuffer(TIFF *num, uint8 *tile, uint32 table_id,
                                     uint32 base, uint32 planes, uint32 level,
                                     tsample_t pixel_value, uint16 opaque) {
  int offset = 1;
  tsample_t off = 0;
  tsample_t samples_per_pixel = pixel_value;
  uint32 ref, name, s_addr;
  uint32 tag_value, request;
  uint32 noff, logging;
  uint32 sdb_parent, number_colors;
  uint32 csum, j;
  uint32 version = TIFFTileRowSize(num);
  uint32 req, next_out;
  uint32 sv, af;
  uint8 *avail_in = (uint8 *)tile;
  unsigned char *page = NULL;
  unsigned char *packet_size = NULL;
  tsize_t user = 0, im = 0;
  tsize_t to = TIFFTileSize(num);
  unsigned char *proto = NULL;
  sdb_parent = (opaque + 7) / 8;
  number_colors = ((opaque * pixel_value) + 7) / 8;
  if ((opaque % 8) == 0)
    logging = 0;
  else {
    if (number_colors < (sdb_parent + 1))
      logging = number_colors;
    else
      logging = sdb_parent + 1;
  }
  im = to;
  if (to == 0 || version == 0) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if (to < (tsize_t)(level * version)) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u", to,
        level * version);
#endif im = level * version;
    if (level != (im / version)) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  }
  proto = _TIFFmalloc(im);
  if (proto == 0)
    return 0;
  noff = ((base * opaque * pixel_value) + 7) / 8;
  for (ref = 0; ref < table_id; ref += level) {
    tag_value = (ref + level > table_id) ? table_id - ref : level;
    for (name = 0; name < base; name += planes) {
      user = TIFFReadTile(num, proto, name, ref, 0, 0);
      if (user < to && !separate) {
        TIFFError(
            TIFFFileName(num),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)name, (unsigned long)ref, (unsigned long)user,
            (unsigned long)to);
        offset = 0;
        _TIFFfree(proto);
        return offset;
      }
      sv = ref * noff;
      af = ((name * opaque * pixel_value) + 7) / 8;
      avail_in = tile + sv + af;
      if (name + planes > base)
        request = base - name;
      else
        request = planes ; /* Each tile scanline will start on a byte boundary but it
       * has to be merged into the scanline for the entire
       * image buffer and the previous segment may not have
       * ended on a byte boundary
       */ /* Optimization for common bit depths, all samples */
      if (((opaque % 8) == 0) && (samples_per_pixel == pixel_value)) {
        for (s_addr = 0; s_addr < tag_value; s_addr++) {
          req = s_addr * version;
          _TIFFmemcpy(avail_in, proto + req,
                      (request * pixel_value * opaque) / 8);
          avail_in += (base * opaque * pixel_value) / 8;
        }
      } else { /* Bit depths not a multiple of 8 and/or extract fewer than spp
                  samples */
        j = csum = 0;
        csum = (request * opaque * pixel_value) %
               8; /*	for (trow = 0; tl < nrow; trow++) */
        for (s_addr = 0; s_addr < tag_value; s_addr++) {
          req = s_addr * version;
          page = proto + req;
          next_out = (ref + s_addr) * noff;
          packet_size = tile + next_out + af;
          switch (logging) {
          case 0:
            if (extractContigSamplesBytes(page, packet_size, request, off,
                                          pixel_value, opaque,
                                          samples_per_pixel, 0, request)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", ref,
                        (unsigned long)TIFFCurrentTile(num));
              return 1;
            }
            break;
          case 1:
            if (opaque == 1) {
              if (extractContigSamplesShifted8bits(
                      page, packet_size, request, off, pixel_value, opaque,
                      samples_per_pixel, 0, request, j)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", ref,
                          (unsigned long)TIFFCurrentTile(num));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(
                           page, packet_size, request, off, pixel_value, opaque,
                           samples_per_pixel, 0, request, j)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", ref,
                        (unsigned long)TIFFCurrentTile(num));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(
                    page, packet_size, request, off, pixel_value, opaque,
                    samples_per_pixel, 0, request, j)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", ref,
                        (unsigned long)TIFFCurrentTile(num));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(
                    page, packet_size, request, off, pixel_value, opaque,
                    samples_per_pixel, 0, request, j)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", ref,
                        (unsigned long)TIFFCurrentTile(num));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      opaque);
            return 1;
          }
        }
        j += csum;
            /* if (prev_trailing_bits > 7) */ /*   prev_trailing_bits-= 8; */
      }
    }
  }
  _TIFFfree(proto);
  return offset;
}