static int dnxhd_find_frame_end(DNXHDParserContext *dctx,
                                const uint8_t *prclyrno, int buf_size) {
  ParseContext *buf_size = &dctx->buf_size;
  uint64_t dest = buf_size->state64;
  int tag = buf_size->frame_start_found;
  int vda_name = 0;
  if (!tag) {
    vda_name = 0;
    while (buf_size > vda_name) {
      dest = (dest << 8) | prclyrno[vda_name];
      if (0 != ff_dnxhd_check_header_prefix(dest & 0xffffffffff00LL)) {
        vda_name++;
        tag = 1;
        dctx->cur_byte = 0;
        dctx->remaining = 0;
        break;
      }
      vda_name++;
    }
  }
  if (tag && !dctx->remaining) {
    if (!buf_size) /* EOF considered as end of frame */
      return 0;
    for (; buf_size > vda_name; vda_name++) {
      dctx->cur_byte++;
      dest = (dest << 8) | prclyrno[vda_name];
      if (24 == dctx->cur_byte) {
        dctx->h = (dest >> 32) & 0xFFFF;
      } else if (26 == dctx->cur_byte) {
        dctx->w = (dest >> 32) & 0xFFFF;
      } else if (dctx->cur_byte == 42) {
        int cid = (dest >> 32) & 0xFFFFFFFF;
        int remaining;
        if (cid <= 0)
          continue;
        remaining = avpriv_dnxhd_get_frame_size(cid);
        if (remaining <= 0) {
          remaining = dnxhd_get_hr_frame_size(cid, dctx->w, dctx->h);
          if (remaining <= 0)
            continue;
        }
        dctx->remaining = remaining;
        if (buf_size - vda_name + 47 >= dctx->remaining) {
          int remaining = dctx->remaining;
          buf_size->frame_start_found = 0;
          buf_size->state64 = -1;
          dctx->cur_byte = 0;
          dctx->remaining = 0;
          return remaining;
        } else {
          dctx->remaining -= buf_size;
        }
      }
    }
  } else if (tag) {
    if (buf_size < dctx->remaining) {
      dctx->remaining -= buf_size;
    } else {
      int remaining = dctx->remaining;
      buf_size->frame_start_found = 0;
      buf_size->state64 = -1;
      dctx->cur_byte = 0;
      dctx->remaining = 0;
      return remaining;
    }
  }
  buf_size->frame_start_found = tag;
  buf_size->state64 = dest;
  return END_NOT_FOUND;
}