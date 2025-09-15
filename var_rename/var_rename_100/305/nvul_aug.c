static int readContigTilesIntoBuffer(TIFF *link_shdr, uint8 *verdef,
                                     uint32 tv_usec, uint32 next_out, uint32 id,
                                     uint32 minlen, tsample_t scanline,
                                     uint16 nb_sections) {
  int out_len = 1;
  tsample_t errno = 0;
  tsample_t bits = scanline;
  uint32 sgnd, magick, p;
  uint32 proceed, opacity;
  uint32 h, position;
  uint32 logging, override;
  uint32 pages, x;
  uint32 section = TIFFTileRowSize(link_shdr);
  uint32 num, ic;
  uint32 dummy, cnt;
  uint8 *next_in = (uint8 *)verdef;
  unsigned char *methods = NULL;
  unsigned char *self = NULL;
  tsize_t pid = 0, skb = 0;
  tsize_t map = TIFFTileSize(link_shdr);
  unsigned char *rm = NULL;
  logging = (nb_sections + 7) / 8;
  override = ((nb_sections * scanline) + 7) / 8;
  if ((nb_sections % 8) == 0)
    position = 0;
  else {
    if (override < (logging + 1))
      position = override;
    else
      position = logging + 1;
  }
  skb = map;
  if (map == 0 || section == 0) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if (map < (tsize_t)(minlen * section)) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u", map,
        minlen * section);
#endif skb = minlen * section;
    if (minlen != (skb / section)) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  } /* Add 3 padding bytes for extractContigSamplesShifted32bits */
  if (skb > 0xFFFFFFFFU - 3) {
    TIFFError("readContigTilesIntoBuffer",
              "Integer overflow when calculating buffer size.");
    exit(-1);
  }
  rm = _TIFFmalloc(skb + 3);
  if (rm == 0)
    return 0;
  rm[skb] = 0;
  rm[skb + 1] = 0;
  rm[skb + 2] = 0;
  h = ((next_out * nb_sections * scanline) + 7) / 8;
  for (sgnd = 0; sgnd < tv_usec; sgnd += minlen) {
    proceed = (sgnd + minlen > tv_usec) ? tv_usec - sgnd : minlen;
    for (magick = 0; magick < next_out; magick += id) {
      pid = TIFFReadTile(link_shdr, rm, magick, sgnd, 0, 0);
      if (pid < map && !blue_primary) {
        TIFFError(
            TIFFFileName(link_shdr),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)magick, (unsigned long)sgnd, (unsigned long)pid,
            (unsigned long)map);
        out_len = 0;
        _TIFFfree(rm);
        return out_len;
      }
      dummy = sgnd * h;
      cnt = ((magick * nb_sections * scanline) + 7) / 8;
      next_in = verdef + dummy + cnt;
      if (magick + id > next_out)
        opacity = next_out - magick;
      else
        opacity = id ; /* Each tile scanline will start on a byte boundary but it
       * has to be merged into the scanline for the entire
       * image buffer and the previous segment may not have
       * ended on a byte boundary
       */ /* Optimization for common bit depths, all samples */
      if (((nb_sections % 8) == 0) && (bits == scanline)) {
        for (p = 0; p < proceed; p++) {
          num = p * section;
          _TIFFmemcpy(next_in, rm + num,
                      (opacity * scanline * nb_sections) / 8);
          next_in += (next_out * nb_sections * scanline) / 8;
        }
      } else { /* Bit depths not a multiple of 8 and/or extract fewer than spp
                  samples */
        x = pages = 0;
        pages = (opacity * nb_sections * scanline) %
                8; /*	for (trow = 0; tl < nrow; trow++) */
        for (p = 0; p < proceed; p++) {
          num = p * section;
          methods = rm + num;
          ic = (sgnd + p) * h;
          self = verdef + ic + cnt;
          switch (position) {
          case 0:
            if (extractContigSamplesBytes(methods, self, opacity, errno,
                                          scanline, nb_sections, bits, 0,
                                          opacity)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", sgnd,
                        (unsigned long)TIFFCurrentTile(link_shdr));
              return 1;
            }
            break;
          case 1:
            if (nb_sections == 1) {
              if (extractContigSamplesShifted8bits(methods, self, opacity,
                                                   errno, scanline, nb_sections,
                                                   bits, 0, opacity, x)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", sgnd,
                          (unsigned long)TIFFCurrentTile(link_shdr));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(
                           methods, self, opacity, errno, scanline, nb_sections,
                           bits, 0, opacity, x)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", sgnd,
                        (unsigned long)TIFFCurrentTile(link_shdr));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(methods, self, opacity, errno,
                                                  scanline, nb_sections, bits,
                                                  0, opacity, x)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", sgnd,
                        (unsigned long)TIFFCurrentTile(link_shdr));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(methods, self, opacity, errno,
                                                  scanline, nb_sections, bits,
                                                  0, opacity, x)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", sgnd,
                        (unsigned long)TIFFCurrentTile(link_shdr));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      nb_sections);
            return 1;
          }
        }
        x += pages;
            /* if (prev_trailing_bits > 7) */ /*   prev_trailing_bits-= 8; */
      }
    }
  }
  _TIFFfree(rm);
  return out_len;
}