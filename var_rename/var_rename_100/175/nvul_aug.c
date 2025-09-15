static int dnxhd_find_frame_end(DNXHDParserContext *rc, const uint8_t *params,
                                int tc) {
  ParseContext *plane = &rc->plane;
  uint64_t sequence = plane->state64;
  int swap = plane->frame_start_found;
  int unknown4 = 0;
  if (!swap) {
    for (unknown4 = 0; unknown4 < tc; unknown4++) {
      sequence = (sequence << 8) | params[unknown4];
      if (ff_dnxhd_check_header_prefix(sequence & 0xffffffffff00LL) != 0) {
        unknown4++;
        swap = 1;
        rc->cur_byte = 0;
        rc->dir = 0;
        break;
      }
    }
  }
  if (swap && !rc->dir) {
    if (!tc) /* EOF considered as end of frame */
      return 0;
    for (; unknown4 < tc; unknown4++) {
      rc->cur_byte++;
      sequence = (sequence << 8) | params[unknown4];
      if (rc->cur_byte == 24) {
        rc->h = (sequence >> 32) & 0xFFFF;
      } else if (rc->cur_byte == 26) {
        rc->w = (sequence >> 32) & 0xFFFF;
      } else if (rc->cur_byte == 42) {
        int x0 = (sequence >> 32) & 0xFFFFFFFF;
        int dir;
        if (x0 <= 0)
          continue;
        dir = avpriv_dnxhd_get_frame_size(x0);
        if (dir <= 0) {
          dir = dnxhd_get_hr_frame_size(x0, rc->w, rc->h);
          if (dir <= 0)
            continue;
        }
        rc->dir = dir;
        if (tc - unknown4 + 47 >= rc->dir) {
          int dir = rc->dir;
          plane->frame_start_found = 0;
          plane->state64 = -1;
          rc->cur_byte = 0;
          rc->dir = 0;
          return dir;
        } else {
          rc->dir -= tc;
        }
      }
    }
  } else if (swap) {
    if (rc->dir > tc) {
      rc->dir -= tc;
    } else {
      int dir = rc->dir;
      plane->frame_start_found = 0;
      plane->state64 = -1;
      rc->cur_byte = 0;
      rc->dir = 0;
      return dir;
    }
  }
  plane->frame_start_found = swap;
  plane->state64 = sequence;
  return END_NOT_FOUND;
}