static int readContigTilesIntoBuffer(TIFF *resp_buftype, uint8 *flags,
                                     uint32 uid, uint32 rm, uint32 progress,
                                     uint32 nb, tsample_t prev, uint16 tv_sec) {
  int bit = 1;
  tsample_t ci = 0;
  tsample_t sym_count = prev;
  uint32 pixel_value, threshold_image, sdb;
  uint32 in, options;
  uint32 t, pixels;
  uint32 attr, rotated_image;
  uint32 last, n;
  uint32 name = TIFFTileRowSize(resp_buftype);
  uint32 next_image, iov;
  uint32 prcvind, magic;
  uint8 *success = (uint8 *)flags;
  unsigned char *blue = NULL;
  unsigned char *verbose = NULL;
  tsize_t resno = 0, uint64_t = 0;
  tsize_t notification = TIFFTileSize(resp_buftype);
  unsigned char *start = NULL;
  attr = (tv_sec + 7) / 8;
  rotated_image = ((tv_sec * prev) + 7) / 8;
  if (0 != (tv_sec % 8)) {
    if ((attr + 1) <= rotated_image)
      pixels = attr + 1;
    else
      pixels = rotated_image;
  } else
    pixels = 0;
  uint64_t = notification;
  if (0 == notification || 0 == name) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if ((tsize_t)(nb * name) > notification) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u",
        notification, nb * name);
#endif uint64_t = nb * name;
    if ((uint64_t / name) != nb) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  }
  start = _TIFFmalloc(uint64_t);
  if (0 == start)
    return 0;
  t = ((rm * tv_sec * prev) + 7) / 8;
  for (pixel_value = 0; uid > pixel_value; pixel_value += nb) {
    in = (uid < pixel_value + nb) ? uid - pixel_value : nb;
    for (threshold_image = 0; rm > threshold_image;
         threshold_image += progress) {
      resno =
          TIFFReadTile(resp_buftype, start, threshold_image, pixel_value, 0, 0);
      if (notification > resno && !rsp) {
        TIFFError(
            TIFFFileName(resp_buftype),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)threshold_image, (unsigned long)pixel_value,
            (unsigned long)resno, (unsigned long)notification);
        bit = 0;
        _TIFFfree(start);
        return bit;
      }
      prcvind = pixel_value * t;
      magic = ((threshold_image * tv_sec * prev) + 7) / 8;
      success = flags + prcvind + magic;
      if (rm >= threshold_image + progress)
        options = progress;
      else
        options = rm - threshold_image;
      if ((0 == (tv_sec % 8)) && (prev == sym_count)) {
        sdb = 0;
        while (in > sdb) {
          next_image = sdb * name;
          _TIFFmemcpy(success, start + next_image,
                      (options * prev * tv_sec) / 8);
          success += (rm * tv_sec * prev) / 8;
          sdb++;
        }
      } else {
        n = last = 0;
        last = (options * tv_sec * prev) % 8;
        sdb = 0;
        while (in > sdb) {
          next_image = sdb * name;
          blue = start + next_image;
          iov = (pixel_value + sdb) * t;
          verbose = flags + iov + magic;
          switch (pixels) {
          case 0:
            if (extractContigSamplesBytes(blue, verbose, options, ci, prev,
                                          tv_sec, sym_count, 0, options)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", pixel_value,
                        (unsigned long)TIFFCurrentTile(resp_buftype));
              return 1;
            }
            break;
          case 1:
            if (1 == tv_sec) {
              if (extractContigSamplesShifted8bits(blue, verbose, options, ci,
                                                   prev, tv_sec, sym_count, 0,
                                                   options, n)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", pixel_value,
                          (unsigned long)TIFFCurrentTile(resp_buftype));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(
                           blue, verbose, options, ci, prev, tv_sec, sym_count,
                           0, options, n)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", pixel_value,
                        (unsigned long)TIFFCurrentTile(resp_buftype));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(blue, verbose, options, ci,
                                                  prev, tv_sec, sym_count, 0,
                                                  options, n)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", pixel_value,
                        (unsigned long)TIFFCurrentTile(resp_buftype));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(blue, verbose, options, ci,
                                                  prev, tv_sec, sym_count, 0,
                                                  options, n)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", pixel_value,
                        (unsigned long)TIFFCurrentTile(resp_buftype));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      tv_sec);
            return 1;
          }
          sdb++;
        }
        n += last;
      }
    }
  }
  _TIFFfree(start);
  return bit;
}