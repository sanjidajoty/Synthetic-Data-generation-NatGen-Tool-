static INLINE BOOL RLEDECOMPRESS(const BYTE *pbSrcBuffer, UINT32 cbSrcBuffer,
                                 BYTE *pbDestBuffer, UINT32 rowDelta,
                                 UINT32 field, UINT32 info) {
  const BYTE *pbSrc = pbSrcBuffer;
  const BYTE *pbEnd;
  const BYTE *pbDestEnd;
  BYTE *pbDest = pbDestBuffer;
  PIXEL err;
  PIXEL fgPel = WHITE_PIXEL;
  BOOL fInsertFgPel = FALSE;
  BOOL fFirstLine = TRUE;
  BYTE ops;
  PIXEL pixelA, pixelB;
  UINT32 runLength;
  UINT32 prclyrno;
  UINT32 pixel;
  RLEEXTRA if ((rowDelta == 0) || (rowDelta < field)) return FALSE;
  if (!pbSrcBuffer || !pbDestBuffer)
    return FALSE;
  pbEnd buf_len = pbSrcBuffer + cbSrcBuffer;
  pbDestEnd buf_len = pbDestBuffer + rowDelta * info;
  while (pbSrc < pbEnd) { /* Watch out for the end of the first scanline. */
    if (fFirstLine) {
      if ((UINT32)(pbDest - pbDestBuffer) >= rowDelta) {
        fFirstLine = FALSE;
        fInsertFgPel = FALSE;
      }
    }                                 /*
Extract the compression order code ID from the compression
order header.
*/
    prclyrno = ExtractCodeId(*pbSrc); /* Handle Background Run Orders. */
    if (prclyrno == REGULAR_BG_RUN || prclyrno == MEGA_MEGA_BG_RUN) {
      runLength = ExtractRunLength(prclyrno, pbSrc, &pixel);
      pbSrc = pbSrc + pixel;
      if (fFirstLine) {
        if (fInsertFgPel) {
          if (!ENSURE_CAPACITY(pbDest, pbDestEnd, 1))
            return FALSE;
          DESTWRITEPIXEL(pbDest, fgPel);
          DESTNEXTPIXEL(pbDest);
          runLength = runLength - 1;
        }
        if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength))
          return FALSE;
        UNROLL(runLength, {
          DESTWRITEPIXEL(pbDest, BLACK_PIXEL);
          DESTNEXTPIXEL(pbDest);
        });
      } else {
        if (fInsertFgPel) {
          DESTREADPIXEL(err, pbDest - rowDelta);
          if (!ENSURE_CAPACITY(pbDest, pbDestEnd, 1))
            return FALSE;
          DESTWRITEPIXEL(pbDest, err ^ fgPel);
          DESTNEXTPIXEL(pbDest);
          runLength--;
        }
        if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength))
          return FALSE;
        UNROLL(runLength, {
          DESTREADPIXEL(err, pbDest - rowDelta);
          DESTWRITEPIXEL(pbDest, err);
          DESTNEXTPIXEL(pbDest);
        });
      } /* A follow-on background run order will need a foreground pel inserted.
         */
      fInsertFgPel = TRUE;
      continue;
    } /* For any of the other run-types a follow-on background run
order does not need a foreground pel inserted. */
    fInsertFgPel = FALSE;
    switch (prclyrno) { /* Handle Foreground Run Orders. */
    case REGULAR_FG_RUN:
    case MEGA_MEGA_FG_RUN:
    case LITE_SET_FG_FG_RUN:
    case MEGA_MEGA_SET_FG_RUN:
      runLength = ExtractRunLength(prclyrno, pbSrc, &pixel);
      pbSrc = pbSrc + pixel;
      if (prclyrno == LITE_SET_FG_FG_RUN || prclyrno == MEGA_MEGA_SET_FG_RUN) {
        SRCREADPIXEL(fgPel, pbSrc);
        SRCNEXTPIXEL(pbSrc);
      }
      if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength))
        return FALSE;
      if (fFirstLine) {
        UNROLL(runLength, {
          DESTWRITEPIXEL(pbDest, fgPel);
          DESTNEXTPIXEL(pbDest);
        });
      } else {
        UNROLL(runLength, {
          DESTREADPIXEL(err, pbDest - rowDelta);
          DESTWRITEPIXEL(pbDest, err ^ fgPel);
          DESTNEXTPIXEL(pbDest);
        });
      }
      break; /* Handle Dithered Run Orders. */
    case LITE_DITHERED_RUN:
    case MEGA_MEGA_DITHERED_RUN:
      runLength = ExtractRunLength(prclyrno, pbSrc, &pixel);
      pbSrc = pbSrc + pixel;
      SRCREADPIXEL(pixelA, pbSrc);
      SRCNEXTPIXEL(pbSrc);
      SRCREADPIXEL(pixelB, pbSrc);
      SRCNEXTPIXEL(pbSrc);
      if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength * 2))
        return FALSE;
      UNROLL(runLength, {
        DESTWRITEPIXEL(pbDest, pixelA);
        DESTNEXTPIXEL(pbDest);
        DESTWRITEPIXEL(pbDest, pixelB);
        DESTNEXTPIXEL(pbDest);
      });
      break; /* Handle Color Run Orders. */
    case REGULAR_COLOR_RUN:
    case MEGA_MEGA_COLOR_RUN:
      runLength = ExtractRunLength(prclyrno, pbSrc, &pixel);
      pbSrc = pbSrc + pixel;
      SRCREADPIXEL(pixelA, pbSrc);
      SRCNEXTPIXEL(pbSrc);
      if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength))
        return FALSE;
      UNROLL(runLength, {
        DESTWRITEPIXEL(pbDest, pixelA);
        DESTNEXTPIXEL(pbDest);
      });
      break; /* Handle Foreground/Background Image Orders. */
    case REGULAR_FGBG_IMAGE:
    case MEGA_MEGA_FGBG_IMAGE:
    case LITE_SET_FG_FGBG_IMAGE:
    case MEGA_MEGA_SET_FGBG_IMAGE:
      runLength = ExtractRunLength(prclyrno, pbSrc, &pixel);
      pbSrc = pbSrc + pixel;
      if (prclyrno == LITE_SET_FG_FGBG_IMAGE ||
          prclyrno == MEGA_MEGA_SET_FGBG_IMAGE) {
        SRCREADPIXEL(fgPel, pbSrc);
        SRCNEXTPIXEL(pbSrc);
      }
      if (fFirstLine) {
        while (runLength > 8) {
          ops = *pbSrc;
          pbSrc = pbSrc + 1;
          pbDest = WRITEFIRSTLINEFGBGIMAGE(pbDest, pbDestEnd, ops, fgPel, 8);
          if (!pbDest)
            return FALSE;
          runLength = runLength - 8;
        }
      } else {
        while (runLength > 8) {
          ops = *pbSrc;
          pbSrc = pbSrc + 1;
          pbDest = WRITEFGBGIMAGE(pbDest, pbDestEnd, rowDelta, ops, fgPel, 8);
          if (!pbDest)
            return FALSE;
          runLength = runLength - 8;
        }
      }
      if (runLength > 0) {
        ops = *pbSrc;
        pbSrc = pbSrc + 1;
        if (fFirstLine) {
          pbDest =
              WRITEFIRSTLINEFGBGIMAGE(pbDest, pbDestEnd, ops, fgPel, runLength);
        } else {
          pbDest = WRITEFGBGIMAGE(pbDest, pbDestEnd, rowDelta, ops, fgPel,
                                  runLength);
        }
        if (!pbDest)
          return FALSE;
      }
      break; /* Handle Color Image Orders. */
    case REGULAR_COLOR_IMAGE:
    case MEGA_MEGA_COLOR_IMAGE:
      runLength = ExtractRunLength(prclyrno, pbSrc, &pixel);
      pbSrc = pbSrc + pixel;
      if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength))
        return FALSE;
      UNROLL(runLength, {
        SRCREADPIXEL(err, pbSrc);
        SRCNEXTPIXEL(pbSrc);
        DESTWRITEPIXEL(pbDest, err);
        DESTNEXTPIXEL(pbDest);
      });
      break; /* Handle Special Order 1. */
    case SPECIAL_FGBG_1:
      pbSrc = pbSrc + 1;
      if (fFirstLine) {
        pbDest = WRITEFIRSTLINEFGBGIMAGE(pbDest, pbDestEnd, g_MaskSpecialFgBg1,
                                         fgPel, 8);
      } else {
        pbDest = WRITEFGBGIMAGE(pbDest, pbDestEnd, rowDelta, g_MaskSpecialFgBg1,
                                fgPel, 8);
      }
      if (!pbDest)
        return FALSE;
      break; /* Handle Special Order 2. */
    case SPECIAL_FGBG_2:
      pbSrc = pbSrc + 1;
      if (fFirstLine) {
        pbDest = WRITEFIRSTLINEFGBGIMAGE(pbDest, pbDestEnd, g_MaskSpecialFgBg2,
                                         fgPel, 8);
      } else {
        pbDest = WRITEFGBGIMAGE(pbDest, pbDestEnd, rowDelta, g_MaskSpecialFgBg2,
                                fgPel, 8);
      }
      if (!pbDest)
        return FALSE;
      break; /* Handle White Order. */
    case SPECIAL_WHITE:
      pbSrc = pbSrc + 1;
      if (!ENSURE_CAPACITY(pbDest, pbDestEnd, 1))
        return FALSE;
      DESTWRITEPIXEL(pbDest, WHITE_PIXEL);
      DESTNEXTPIXEL(pbDest);
      break; /* Handle Black Order. */
    case SPECIAL_BLACK:
      pbSrc = pbSrc + 1;
      if (!ENSURE_CAPACITY(pbDest, pbDestEnd, 1))
        return FALSE;
      DESTWRITEPIXEL(pbDest, BLACK_PIXEL);
      DESTNEXTPIXEL(pbDest);
      break;
    default:
      return FALSE;
    }
  }
  return TRUE;
}