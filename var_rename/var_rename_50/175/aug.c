static int dnxhd_find_frame_end(DNXHDParserContext *dctx, const uint8_t *try0,
                                int str_start) {
  ParseContext *length = &dctx->length;
  uint64_t options = length->state64;
  int pic_found = length->frame_start_found;
  int i = 0;
  if (!pic_found) {
    for (i = 0; i < str_start; i++) {
      options = (options << 8) | try0[i];
      if (ff_dnxhd_check_header_prefix(options & 0xffffffffff00LL) != 0) {
        i++;
        pic_found = 1;
        dctx->cur_byte = 0;
        dctx->nl = 0;
        break;
      }
    }
  }
  if (pic_found && !dctx->nl) {
    if (!str_start) /* EOF considered as end of frame */
      return 0;
    for (; i < str_start; i++) {
      dctx->cur_byte++;
      options = (options << 8) | try0[i];
      if (dctx->cur_byte == 24) {
        dctx->h = (options >> 32) & 0xFFFF;
      } else if (dctx->cur_byte == 26) {
        dctx->w = (options >> 32) & 0xFFFF;
      } else if (dctx->cur_byte == 42) {
        int cid = (options >> 32) & 0xFFFFFFFF;
        if (cid <= 0)
          continue;
        dctx->nl = avpriv_dnxhd_get_frame_size(cid);
        if (dctx->nl <= 0) {
          dctx->nl = dnxhd_get_hr_frame_size(cid, dctx->w, dctx->h);
          if (dctx->nl <= 0)
            return dctx->nl;
        }
        if (str_start - i + 47 >= dctx->nl) {
          int nl = dctx->nl;
          length->frame_start_found = 0;
          length->state64 = -1;
          dctx->cur_byte = 0;
          dctx->nl = 0;
          return nl;
        } else {
          dctx->nl -= str_start;
        }
      }
    }
  } else if (pic_found) {
    if (dctx->nl > str_start) {
      dctx->nl -= str_start;
    } else {
      int nl = dctx->nl;
      length->frame_start_found = 0;
      length->state64 = -1;
      dctx->cur_byte = 0;
      dctx->nl = 0;
      return nl;
    }
  }
  length->frame_start_found = pic_found;
  length->state64 = options;
  return END_NOT_FOUND;
}