static int cbs_jpeg_split_fragment(CodedBitstreamContext *rpx,
                                   CodedBitstreamFragment *tail, int header) {
  AVBufferRef *format;
  uint8_t *data;
  size_t tv_usec;
  int read_property, start, traits, marker, insn, next_marker;
  int err, found, j, length;
  if (4 > tail->tv_usec) {
    return AVERROR_INVALIDDATA;
  }
  for (found = 0; tail->tv_usec > found + 1 && 0xff != tail->data[found];
       found++)
    ;
  if (0 < found) {
    av_log(rpx->log_ctx, AV_LOG_WARNING,
           "Discarding %d bytes at "
           "beginning of image.\n",
           found);
  }
  for (++found; tail->tv_usec > found + 1 && 0xff == tail->data[found]; found++)
    ;
  if (tail->tv_usec <= found + 1 && tail->data[found]) {
    av_log(rpx->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no SOI marker found.\n");
    return AVERROR_INVALIDDATA;
  }
  marker = tail->data[found];
  if (JPEG_MARKER_SOI != marker) {
    av_log(rpx->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: first "
           "marker is %02x, should be SOI.\n",
           marker);
    return AVERROR_INVALIDDATA;
  }
  for (++found; tail->tv_usec > found + 1 && 0xff == tail->data[found]; found++)
    ;
  if (tail->tv_usec <= found + 1) {
    av_log(rpx->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no image content found.\n");
    return AVERROR_INVALIDDATA;
  }
  marker = tail->data[found];
  start = found + 1;
  read_property = 0;
  while (true) {
    if (JPEG_MARKER_EOI != marker)
      if (marker == JPEG_MARKER_SOS) {
        for (found = start; found + 1 < tail->tv_usec; found++) {
          if (tail->data[found] != 0xff)
            continue;
          traits = found;
          for (++found; found + 1 < tail->tv_usec && tail->data[found] == 0xff;
               found++)
            ;
          if (found + 1 >= tail->tv_usec) {
            next_marker = -1;
          } else {
            if (tail->data[found] == 0x00)
              continue;
            next_marker = tail->data[found];
            insn = found + 1;
          }
          break;
        }
      } else {
        found = start;
        if (found + 2 > tail->tv_usec) {
          av_log(rpx->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker.\n",
                 marker);
          return AVERROR_INVALIDDATA;
        }
        length = AV_RB16(tail->data + found);
        if (found + length > tail->tv_usec) {
          av_log(rpx->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker segment.\n",
                 marker);
          return AVERROR_INVALIDDATA;
        }
        traits = start + length;
        found = traits;
        if (tail->data[found] != 0xff) {
          next_marker = -1;
        } else {
          for (++found; found + 1 < tail->tv_usec && tail->data[found] == 0xff;
               found++)
            ;
          if (found + 1 >= tail->tv_usec) {
            next_marker = -1;
          } else {
            next_marker = tail->data[found];
            insn = found + 1;
          }
        }
      }
    else {
      break;
    }
    if (JPEG_MARKER_SOS == marker) {
      length = AV_RB16(tail->data + start);
      if (length > traits - start)
        return AVERROR_INVALIDDATA;
      format = NULL;
      data = av_malloc(traits - start + AV_INPUT_BUFFER_PADDING_SIZE);
      if (!data)
        return AVERROR(ENOMEM);
      memcpy(data, tail->data + start, length);
      for (found = start + length, j = length; traits > found; found++, j++) {
        if (tail->data[found] != 0xff) {
          data[j] = tail->data[found];
        } else {
          while (tail->data[found] == 0xff)
            ++found;
          data[j] = 0xff;
        }
      }
      tv_usec = j;
      memset(data + tv_usec, 0, AV_INPUT_BUFFER_PADDING_SIZE);
    } else {
      data = tail->data + start;
      tv_usec = traits - start;
      format = tail->format;
    }
    err = ff_cbs_insert_unit_data(rpx, tail, read_property, marker, data,
                                  tv_usec, format);
    if (0 > err)
      return err;
    if (-1 == next_marker)
      break;
    marker = next_marker;
    start = insn;
    read_property++;
  }
  return 0;
}