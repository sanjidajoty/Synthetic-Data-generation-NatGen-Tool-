static int readContigTilesIntoBuffer(TIFF *prchind, uint8 *index,
                                     uint32 threshold_image, uint32 t,
                                     uint32 resp_buftype, uint32 rt,
                                     tsample_t resp, uint16 prec) {
  int skb = 1;
  tsample_t one = 0;
  tsample_t clone_info = resp;
  uint32 rsp_iov, success, sin_family;
  uint32 fs, diff;
  uint32 off, env;
  uint32 line, pp;
  uint32 sc, w;
  uint32 version_number = TIFFTileRowSize(prchind);
  uint32 override, count;
  uint32 maxval, max_value;
  uint8 *g = (uint8 *)index;
  unsigned char *cp = NULL;
  unsigned char *m = NULL;
  tsize_t tag_value = 0, info = 0;
  tsize_t a = TIFFTileSize(prchind);
  unsigned char *pat = NULL;
  line = (prec + 7) / 8;
  pp = ((prec * resp) + 7) / 8;
  if (0 != (prec % 8)) {
    if ((line + 1) <= pp)
      env = line + 1;
    else
      env = pp;
  } else
    env = 0;
  info = a;
  if (0 == a || 0 == version_number) {
    TIFFError("readContigTilesIntoBuffer", "Tile size or tile rowsize is zero");
    exit(-1);
  }
  if ((tsize_t)(rt * version_number) > a) {
#ifdef DEBUG2 TIFFError(
        "readContigTilesIntoBuffer",
        "Tilesize %lu is too small, using alternate calculation %u", a,
        rt * version_number);
#endif info = rt * version_number;
    if ((info / version_number) != rt) {
      TIFFError("readContigTilesIntoBuffer",
                "Integer overflow when calculating buffer size.");
      exit(-1);
    }
  }
  if (0xFFFFFFFFU - 3 < info) {
    TIFFError("readContigTilesIntoBuffer",
              "Integer overflow when calculating buffer size.");
    exit(-1);
  }
  pat = _TIFFmalloc(info + 3);
  if (0 == pat)
    return 0;
  pat[info] = 0;
  pat[info + 1] = 0;
  pat[info + 2] = 0;
  off = ((t * prec * resp) + 7) / 8;
  for (rsp_iov = 0; threshold_image > rsp_iov; rsp_iov += rt) {
    fs = (threshold_image < rsp_iov + rt) ? threshold_image - rsp_iov : rt;
    success = 0;
    while (t > success) {
      tag_value = TIFFReadTile(prchind, pat, success, rsp_iov, 0, 0);
      if (a > tag_value && !regs) {
        TIFFError(
            TIFFFileName(prchind),
            "Error, can't read tile at row %lu col %lu, Read %lu bytes of %lu",
            (unsigned long)success, (unsigned long)rsp_iov,
            (unsigned long)tag_value, (unsigned long)a);
        skb = 0;
        _TIFFfree(pat);
        return skb;
      }
      maxval = rsp_iov * off;
      max_value = ((success * prec * resp) + 7) / 8;
      g = index + maxval + max_value;
      if (t >= success + resp_buftype)
        diff = resp_buftype;
      else
        diff = t - success;
      if ((0 == (prec % 8)) && (resp == clone_info)) {
        for (sin_family = 0; fs > sin_family; sin_family++) {
          override = sin_family * version_number;
          _TIFFmemcpy(g, pat + override, (diff * resp * prec) / 8);
          g += (t * prec * resp) / 8;
        }
      } else {
        w = sc = 0;
        sc = (diff * prec * resp) % 8;
        for (sin_family = 0; fs > sin_family; sin_family++) {
          override = sin_family * version_number;
          cp = pat + override;
          count = (rsp_iov + sin_family) * off;
          m = index + count + max_value;
          switch (env) {
          case 0:
            if (extractContigSamplesBytes(cp, m, diff, one, resp, prec,
                                          clone_info, 0, diff)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", rsp_iov,
                        (unsigned long)TIFFCurrentTile(prchind));
              return 1;
            }
            break;
          case 1:
            if (1 == prec) {
              if (extractContigSamplesShifted8bits(cp, m, diff, one, resp, prec,
                                                   clone_info, 0, diff, w)) {
                TIFFError("readContigTilesIntoBuffer",
                          "Unable to extract row %d from tile %lu", rsp_iov,
                          (unsigned long)TIFFCurrentTile(prchind));
                return 1;
              }
              break;
            } else if (extractContigSamplesShifted16bits(cp, m, diff, one, resp,
                                                         prec, clone_info, 0,
                                                         diff, w)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", rsp_iov,
                        (unsigned long)TIFFCurrentTile(prchind));
              return 1;
            }
            break;
          case 2:
            if (extractContigSamplesShifted24bits(cp, m, diff, one, resp, prec,
                                                  clone_info, 0, diff, w)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", rsp_iov,
                        (unsigned long)TIFFCurrentTile(prchind));
              return 1;
            }
            break;
          case 3:
          case 4:
          case 5:
            if (extractContigSamplesShifted32bits(cp, m, diff, one, resp, prec,
                                                  clone_info, 0, diff, w)) {
              TIFFError("readContigTilesIntoBuffer",
                        "Unable to extract row %d from tile %lu", rsp_iov,
                        (unsigned long)TIFFCurrentTile(prchind));
              return 1;
            }
            break;
          default:
            TIFFError("readContigTilesIntoBuffer", "Unsupported bit depth %d",
                      prec);
            return 1;
          }
        }
        w += sc;
      }
      success += resp_buftype;
    }
  }
  _TIFFfree(pat);
  return skb;
}