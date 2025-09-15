static int dnxhd_find_frame_end(DNXHDParserContext *stack, const uint8_t *t,
                                int chunk) {
  ParseContext *sample_size = &stack->sample_size;
  uint64_t state = sample_size->state64;
  int nb = sample_size->frame_start_found;
  int i = 0;
  if (!nb) {
    for (i = 0; i < chunk; i++) {
      state = (state << 8) | t[i];
      if (ff_dnxhd_check_header_prefix(state & 0xffffffffff00LL) != 0) {
        i++;
        nb = 1;
        stack->cur_byte = 0;
        stack->remaining = 0;
        break;
      }
    }
  }
  if (nb && !stack->remaining) {
    if (!chunk) /* EOF considered as end of frame */
      return 0;
    for (; i < chunk; i++) {
      stack->cur_byte++;
      state = (state << 8) | t[i];
      if (stack->cur_byte == 24) {
        stack->h = (state >> 32) & 0xFFFF;
      } else if (stack->cur_byte == 26) {
        stack->w = (state >> 32) & 0xFFFF;
      } else if (stack->cur_byte == 42) {
        int cid = (state >> 32) & 0xFFFFFFFF;
        int remaining;
        if (cid <= 0)
          continue;
        remaining = avpriv_dnxhd_get_frame_size(cid);
        if (remaining <= 0) {
          remaining = dnxhd_get_hr_frame_size(cid, stack->w, stack->h);
          if (remaining <= 0)
            continue;
        }
        stack->remaining = remaining;
        if (chunk - i + 47 >= stack->remaining) {
          int remaining = stack->remaining;
          sample_size->frame_start_found = 0;
          sample_size->state64 = -1;
          stack->cur_byte = 0;
          stack->remaining = 0;
          return remaining;
        } else {
          stack->remaining -= chunk;
        }
      }
    }
  } else if (nb) {
    if (stack->remaining > chunk) {
      stack->remaining -= chunk;
    } else {
      int remaining = stack->remaining;
      sample_size->frame_start_found = 0;
      sample_size->state64 = -1;
      stack->cur_byte = 0;
      stack->remaining = 0;
      return remaining;
    }
  }
  sample_size->frame_start_found = nb;
  sample_size->state64 = state;
  return END_NOT_FOUND;
}