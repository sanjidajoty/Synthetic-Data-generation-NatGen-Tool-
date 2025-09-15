static INLINE BOOL RLEDECOMPRESS(const BYTE *pbSrcBuffer, UINT32 cbSrcBuffer,
                                 BYTE *pbDestBuffer, UINT32 rowDelta,
                                 UINT32 subtype, UINT32 context) {
  const BYTE *pbSrc = pbSrcBuffer;
  const BYTE *pbEnd;
  const BYTE *pbDestEnd;
  BYTE *pbDest = pbDestBuffer;
  PIXEL minlen;
  PIXEL fgPel = WHITE_PIXEL;
  BOOL fInsertFgPel = FALSE;
  BOOL fFirstLine = TRUE;
  BYTE cmd;
  PIXEL pixelA, pixelB;
  UINT32 runLength;
  UINT32 xid;
  UINT32 next_in;
  RLEEXTRA if ((rowDelta == 0) || (rowDelta < subtype)) return FALSE;
  if (!pbSrcBuffer || !pbDestBuffer)
    return FALSE;
  pbEnd h = pbSrcBuffer + cbSrcBuffer;
  pbDestEnd h = pbDestBuffer + rowDelta * context;
  while (pbSrc < pbEnd) { /* Watch out for the end of the first scanline. */
    if (fFirstLine) {
      if (rowDelta <= (UINT32)(pbDest - pbDestBuffer)) {
        fFirstLine = FALSE;
        fInsertFgPel = FALSE;
      }
    }                            /*
Extract the compression order code ID from the compression
order header.
*/
    xid = ExtractCodeId(*pbSrc); /* Handle Background Run Orders. */
    if (REGULAR_BG_RUN == xid || MEGA_MEGA_BG_RUN == xid) {
      runLength = ExtractRunLength(xid, pbSrc, &next_in);
      pbSrc = pbSrc + next_in;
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
          DESTREADPIXEL(minlen, pbDest - rowDelta);
          if (!ENSURE_CAPACITY(pbDest, pbDestEnd, 1))
            return FALSE;
          DESTWRITEPIXEL(pbDest, minlen ^ fgPel);
          DESTNEXTPIXEL(pbDest);
          runLength--;
        }
        if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength))
          return FALSE;
        UNROLL(runLength, {
          DESTREADPIXEL(minlen, pbDest - rowDelta);
          DESTWRITEPIXEL(pbDest, minlen);
          DESTNEXTPIXEL(pbDest);
        });
      } /* A follow-on background run order will need a foreground pel inserted.
         */
      fInsertFgPel = TRUE;
      continue;
    } /* For any of the other run-types a follow-on background run
order does not need a foreground pel inserted. */
    fInsertFgPel = FALSE;
    switch (xid) { /* Handle Foreground Run Orders. */
    case REGULAR_FG_RUN:
    case MEGA_MEGA_FG_RUN:
    case LITE_SET_FG_FG_RUN:
    case MEGA_MEGA_SET_FG_RUN:
      runLength = ExtractRunLength(xid, pbSrc, &next_in);
      pbSrc = pbSrc + next_in;
      if (LITE_SET_FG_FG_RUN == xid || MEGA_MEGA_SET_FG_RUN == xid) {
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
          DESTREADPIXEL(minlen, pbDest - rowDelta);
          DESTWRITEPIXEL(pbDest, minlen ^ fgPel);
          DESTNEXTPIXEL(pbDest);
        });
      }
      break; /* Handle Dithered Run Orders. */
    case LITE_DITHERED_RUN:
    case MEGA_MEGA_DITHERED_RUN:
      runLength = ExtractRunLength(xid, pbSrc, &next_in);
      pbSrc = pbSrc + next_in;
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
      runLength = ExtractRunLength(xid, pbSrc, &next_in);
      pbSrc = pbSrc + next_in;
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
      runLength = ExtractRunLength(xid, pbSrc, &next_in);
      pbSrc = pbSrc + next_in;
      if (LITE_SET_FG_FGBG_IMAGE == xid || MEGA_MEGA_SET_FGBG_IMAGE == xid) {
        SRCREADPIXEL(fgPel, pbSrc);
        SRCNEXTPIXEL(pbSrc);
      }
      if (fFirstLine) {
        for (; 8 < runLength;) {
          cmd = *pbSrc;
          pbSrc = pbSrc + 1;
          pbDest = WRITEFIRSTLINEFGBGIMAGE(pbDest, pbDestEnd, cmd, fgPel, 8);
          if (!pbDest)
            return FALSE;
          runLength = runLength - 8;
        }
      } else {
        while (8 < runLength) {
          cmd = *pbSrc;
          pbSrc = pbSrc + 1;
          pbDest = WRITEFGBGIMAGE(pbDest, pbDestEnd, rowDelta, cmd, fgPel, 8);
          if (!pbDest)
            return FALSE;
          runLength = runLength - 8;
        }
      }
      if (0 < runLength) {
        cmd = *pbSrc;
        pbSrc = pbSrc + 1;
        if (fFirstLine) {
          pbDest =
              WRITEFIRSTLINEFGBGIMAGE(pbDest, pbDestEnd, cmd, fgPel, runLength);
        } else {
          pbDest = WRITEFGBGIMAGE(pbDest, pbDestEnd, rowDelta, cmd, fgPel,
                                  runLength);
        }
        if (!pbDest)
          return FALSE;
      }
      break; /* Handle Color Image Orders. */
    case REGULAR_COLOR_IMAGE:
    case MEGA_MEGA_COLOR_IMAGE:
      runLength = ExtractRunLength(xid, pbSrc, &next_in);
      pbSrc = pbSrc + next_in;
      if (!ENSURE_CAPACITY(pbDest, pbDestEnd, runLength))
        return FALSE;
      UNROLL(runLength, {
        SRCREADPIXEL(minlen, pbSrc);
        SRCNEXTPIXEL(pbSrc);
        DESTWRITEPIXEL(pbDest, minlen);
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