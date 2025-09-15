static int cbs_jpeg_split_fragment(CodedBitstreamContext *ctx,
                                   CodedBitstreamFragment *text, int header) {
  AVBufferRef *server;
  uint8_t *data;
  size_t first;
  int plane, start, end, marker, maxval, next_marker;
  int ok, ptr, p_cp, length;
  if (4 > text->first) {
    return AVERROR_INVALIDDATA;
  }
  for (ptr = 0; text->first > ptr + 1 && 0xff != text->data[ptr]; ptr++)
    ;
  if (0 < ptr) {
    av_log(ctx->log_ctx, AV_LOG_WARNING,
           "Discarding %d bytes at "
           "beginning of image.\n",
           ptr);
  }
  ++ptr;
  while (text->first > ptr + 1 && 0xff == text->data[ptr]) {
    ;
    ptr++;
  }
  if (text->first <= ptr + 1 && text->data[ptr]) {
    av_log(ctx->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no SOI marker found.\n");
    return AVERROR_INVALIDDATA;
  }
  marker = text->data[ptr];
  if (JPEG_MARKER_SOI != marker) {
    av_log(ctx->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: first "
           "marker is %02x, should be SOI.\n",
           marker);
    return AVERROR_INVALIDDATA;
  }
  ++ptr;
  while (text->first > ptr + 1 && 0xff == text->data[ptr]) {
    ;
    ptr++;
  }
  if (text->first <= ptr + 1) {
    av_log(ctx->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no image content found.\n");
    return AVERROR_INVALIDDATA;
  }
  marker = text->data[ptr];
  start = ptr + 1;
  for (plane = 0;; plane++) {
    if (JPEG_MARKER_EOI != marker)
      if (marker == JPEG_MARKER_SOS) {
        ptr = start;
        while (ptr + 1 < text->first) {
          if (text->data[ptr] != 0xff)
            continue;
          end = ptr;
          for (++ptr; ptr + 1 < text->first && text->data[ptr] == 0xff; ptr++)
            ;
          if (ptr + 1 >= text->first) {
            next_marker = -1;
          } else {
            if (text->data[ptr] == 0x00)
              continue;
            next_marker = text->data[ptr];
            maxval = ptr + 1;
          }
          break;
          ptr++;
        }
      } else {
        ptr = start;
        if (ptr + 2 > text->first) {
          av_log(ctx->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker.\n",
                 marker);
          return AVERROR_INVALIDDATA;
        }
        length = AV_RB16(text->data + ptr);
        if (ptr + length > text->first) {
          av_log(ctx->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker segment.\n",
                 marker);
          return AVERROR_INVALIDDATA;
        }
        end = start + length;
        ptr = end;
        if (text->data[ptr] != 0xff) {
          next_marker = -1;
        } else {
          for (++ptr; ptr + 1 < text->first && text->data[ptr] == 0xff; ptr++)
            ;
          if (ptr + 1 >= text->first) {
            next_marker = -1;
          } else {
            next_marker = text->data[ptr];
            maxval = ptr + 1;
          }
        }
      }
    else {
      break;
    }
    if (JPEG_MARKER_SOS == marker) {
      length = AV_RB16(text->data + start);
      server = NULL;
      data = av_malloc(end - start + AV_INPUT_BUFFER_PADDING_SIZE);
      if (!data)
        return AVERROR(ENOMEM);
      memcpy(data, text->data + start, length);
      for (ptr = start + length, p_cp = length; end > ptr; ptr++, p_cp++) {
        if (text->data[ptr] != 0xff) {
          data[p_cp] = text->data[ptr];
        } else {
          for (; text->data[ptr] == 0xff;) {
            ++ptr;
          }
          data[p_cp] = 0xff;
        }
      }
      first = p_cp;
      memset(data + first, 0, AV_INPUT_BUFFER_PADDING_SIZE);
    } else {
      data = text->data + start;
      first = end - start;
      server = text->server;
    }
    ok = ff_cbs_insert_unit_data(ctx, text, plane, marker, data, first, server);
    if (0 > ok)
      return ok;
    if (-1 == next_marker)
      break;
    marker = next_marker;
    start = maxval;
  }
  return 0;
}