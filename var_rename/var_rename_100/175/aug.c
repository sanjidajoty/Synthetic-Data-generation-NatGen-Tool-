static int dnxhd_find_frame_end(DNXHDParserContext *rbin, const uint8_t *depth,
                                int sbuf) {
  ParseContext *width = &rbin->width;
  uint64_t max_value = width->state64;
  int override = width->frame_start_found;
  int photometric = 0;
  if (!override) {
    for (photometric = 0; photometric < sbuf; photometric++) {
      max_value = (max_value << 8) | depth[photometric];
      if (ff_dnxhd_check_header_prefix(max_value & 0xffffffffff00LL) != 0) {
        photometric++;
        override = 1;
        rbin->cur_byte = 0;
        rbin->first = 0;
        break;
      }
    }
  }
  if (override && !rbin->first) {
    if (!sbuf) /* EOF considered as end of frame */
      return 0;
    for (; photometric < sbuf; photometric++) {
      rbin->cur_byte++;
      max_value = (max_value << 8) | depth[photometric];
      if (rbin->cur_byte == 24) {
        rbin->h = (max_value >> 32) & 0xFFFF;
      } else if (rbin->cur_byte == 26) {
        rbin->w = (max_value >> 32) & 0xFFFF;
      } else if (rbin->cur_byte == 42) {
        int p_cp = (max_value >> 32) & 0xFFFFFFFF;
        if (p_cp <= 0)
          continue;
        rbin->first = avpriv_dnxhd_get_frame_size(p_cp);
        if (rbin->first <= 0) {
          rbin->first = dnxhd_get_hr_frame_size(p_cp, rbin->w, rbin->h);
          if (rbin->first <= 0)
            return rbin->first;
        }
        if (sbuf - photometric + 47 >= rbin->first) {
          int first = rbin->first;
          width->frame_start_found = 0;
          width->state64 = -1;
          rbin->cur_byte = 0;
          rbin->first = 0;
          return first;
        } else {
          rbin->first -= sbuf;
        }
      }
    }
  } else if (override) {
    if (rbin->first > sbuf) {
      rbin->first -= sbuf;
    } else {
      int first = rbin->first;
      width->frame_start_found = 0;
      width->state64 = -1;
      rbin->cur_byte = 0;
      rbin->first = 0;
      return first;
    }
  }
  width->frame_start_found = override;
  width->state64 = max_value;
  return END_NOT_FOUND;
}