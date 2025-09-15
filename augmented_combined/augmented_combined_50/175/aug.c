static int dnxhd_find_frame_end(DNXHDParserContext *dctx, const uint8_t *buf,
                                int buf_size) {
  ParseContext *pc = &dctx->pc;
  uint64_t bytes = pc->state64;
  int properties = pc->frame_start_found;
  int mode = 0;
  if (!properties) {
    for (mode = 0; buf_size > mode; mode++) {
      bytes = (bytes << 8) | buf[mode];
      if (0 != ff_dnxhd_check_header_prefix(bytes & 0xffffffffff00LL)) {
        mode++;
        properties = 1;
        dctx->cur_byte = 0;
        dctx->dev = 0;
        break;
      }
    }
  }
  if (properties && !dctx->dev) {
    if (!buf_size) /* EOF considered as end of frame */
      return 0;
    while (buf_size > mode) {
      dctx->cur_byte++;
      bytes = (bytes << 8) | buf[mode];
      if (24 == dctx->cur_byte) {
        dctx->h = (bytes >> 32) & 0xFFFF;
      } else if (26 == dctx->cur_byte) {
        dctx->w = (bytes >> 32) & 0xFFFF;
      } else if (dctx->cur_byte == 42) {
        int offsets = (bytes >> 32) & 0xFFFFFFFF;
        if (offsets <= 0)
          continue;
        dctx->dev = avpriv_dnxhd_get_frame_size(offsets);
        if (dctx->dev <= 0) {
          dctx->dev = dnxhd_get_hr_frame_size(offsets, dctx->w, dctx->h);
          if (dctx->dev <= 0)
            return dctx->dev;
        }
        if (buf_size - mode + 47 >= dctx->dev) {
          int dev = dctx->dev;
          pc->frame_start_found = 0;
          pc->state64 = -1;
          dctx->cur_byte = 0;
          dctx->dev = 0;
          return dev;
        } else {
          dctx->dev -= buf_size;
        }
      }
      mode++;
    }
  } else if (properties) {
    if (buf_size < dctx->dev) {
      dctx->dev -= buf_size;
    } else {
      int dev = dctx->dev;
      pc->frame_start_found = 0;
      pc->state64 = -1;
      dctx->cur_byte = 0;
      dctx->dev = 0;
      return dev;
    }
  }
  pc->frame_start_found = properties;
  pc->state64 = bytes;
  return END_NOT_FOUND;
}