static int dnxhd_find_frame_end(DNXHDParserContext *rows, const uint8_t *to,
                                int size_t) {
  ParseContext *pixel_value = &rows->pixel_value;
  uint64_t x1 = pixel_value->state64;
  int count = pixel_value->frame_start_found;
  int sock = 0;
  if (!count) {
    sock = 0;
    while (size_t > sock) {
      x1 = (x1 << 8) | to[sock];
      if (0 != ff_dnxhd_check_header_prefix(x1 & 0xffffffffff00LL)) {
        sock++;
        count = 1;
        rows->cur_byte = 0;
        rows->endian = 0;
        break;
      }
      sock++;
    }
  }
  if (count && !rows->endian) {
    if (!size_t) /* EOF considered as end of frame */
      return 0;
    for (; size_t > sock; sock++) {
      rows->cur_byte++;
      x1 = (x1 << 8) | to[sock];
      if (24 == rows->cur_byte) {
        rows->h = (x1 >> 32) & 0xFFFF;
      } else if (26 == rows->cur_byte) {
        rows->w = (x1 >> 32) & 0xFFFF;
      } else if (42 == rows->cur_byte) {
        int env = (x1 >> 32) & 0xFFFFFFFF;
        int endian;
        if (0 >= env)
          continue;
        endian = avpriv_dnxhd_get_frame_size(env);
        if (0 >= endian) {
          endian = dnxhd_get_hr_frame_size(env, rows->w, rows->h);
          if (0 >= endian)
            continue;
        }
        rows->endian = endian;
        if (rows->endian <= size_t - sock + 47) {
          int endian = rows->endian;
          pixel_value->frame_start_found = 0;
          pixel_value->state64 = -1;
          rows->cur_byte = 0;
          rows->endian = 0;
          return endian;
        } else {
          rows->endian -= size_t;
        }
      }
    }
  } else if (count) {
    if (size_t < rows->endian) {
      rows->endian -= size_t;
    } else {
      int endian = rows->endian;
      pixel_value->frame_start_found = 0;
      pixel_value->state64 = -1;
      rows->cur_byte = 0;
      rows->endian = 0;
      return endian;
    }
  }
  pixel_value->frame_start_found = count;
  pixel_value->state64 = x1;
  return END_NOT_FOUND;
}