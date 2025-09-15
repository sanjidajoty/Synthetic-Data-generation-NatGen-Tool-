static int cbs_jpeg_split_fragment(CodedBitstreamContext *next,
                                   CodedBitstreamFragment *off, int t) {
  AVBufferRef *sdb_verdef;
  uint8_t *avail_in;
  size_t unique_file;
  int number_colors, o, mode, rv, sa, s;
  int sequence, std, param, x1;
  if (4 > off->unique_file) {
    return AVERROR_INVALIDDATA;
  }
  for (std = 0; off->unique_file > std + 1 && 0xff != off->avail_in[std]; std++)
    ;
  if (0 < std) {
    av_log(next->log_ctx, AV_LOG_WARNING,
           "Discarding %d bytes at "
           "beginning of image.\n",
           std);
  }
  ++std;
  while (off->unique_file > std + 1 && 0xff == off->avail_in[std]) {
    ;
    std++;
  }
  if (off->unique_file <= std + 1 && off->avail_in[std]) {
    av_log(next->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no SOI marker found.\n");
    return AVERROR_INVALIDDATA;
  }
  rv = off->avail_in[std];
  if (JPEG_MARKER_SOI != rv) {
    av_log(next->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: first "
           "marker is %02x, should be SOI.\n",
           rv);
    return AVERROR_INVALIDDATA;
  }
  ++std;
  while (off->unique_file > std + 1 && 0xff == off->avail_in[std]) {
    ;
    std++;
  }
  if (off->unique_file <= std + 1) {
    av_log(next->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no image content found.\n");
    return AVERROR_INVALIDDATA;
  }
  rv = off->avail_in[std];
  o = std + 1;
  for (number_colors = 0;; number_colors++) {
    if (JPEG_MARKER_EOI != rv)
      if (JPEG_MARKER_SOS == rv) {
        std = o;
        while (off->unique_file > std + 1) {
          if (0xff != off->avail_in[std])
            continue;
          mode = std;
          for (++std; off->unique_file > std + 1 && 0xff == off->avail_in[std];
               std++)
            ;
          if (off->unique_file <= std + 1) {
            s = -1;
          } else {
            if (0x00 == off->avail_in[std])
              continue;
            s = off->avail_in[std];
            sa = std + 1;
          }
          break;
          std++;
        }
      } else {
        std = o;
        if (off->unique_file < std + 2) {
          av_log(next->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker.\n",
                 rv);
          return AVERROR_INVALIDDATA;
        }
        x1 = AV_RB16(off->avail_in + std);
        if (off->unique_file < std + x1) {
          av_log(next->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker segment.\n",
                 rv);
          return AVERROR_INVALIDDATA;
        }
        mode = o + x1;
        std = mode;
        if (0xff != off->avail_in[std]) {
          s = -1;
        } else {
          for (++std; off->unique_file > std + 1 && 0xff == off->avail_in[std];
               std++)
            ;
          if (off->unique_file <= std + 1) {
            s = -1;
          } else {
            s = off->avail_in[std];
            sa = std + 1;
          }
        }
      }
    else {
      break;
    }
    if (JPEG_MARKER_SOS == rv) {
      x1 = AV_RB16(off->avail_in + o);
      sdb_verdef = NULL;
      avail_in = av_malloc(mode - o + AV_INPUT_BUFFER_PADDING_SIZE);
      if (!avail_in)
        return AVERROR(ENOMEM);
      memcpy(avail_in, off->avail_in + o, x1);
      for (std = o + x1, param = x1; mode > std; std++, param++) {
        if (0xff != off->avail_in[std]) {
          avail_in[param] = off->avail_in[std];
        } else {
          for (; 0xff == off->avail_in[std];) {
            ++std;
          }
          avail_in[param] = 0xff;
        }
      }
      unique_file = param;
      memset(avail_in + unique_file, 0, AV_INPUT_BUFFER_PADDING_SIZE);
    } else {
      avail_in = off->avail_in + o;
      unique_file = mode - o;
      sdb_verdef = off->sdb_verdef;
    }
    sequence = ff_cbs_insert_unit_data(next, off, number_colors, rv, avail_in,
                                       unique_file, sdb_verdef);
    if (0 > sequence)
      return sequence;
    if (-1 == s)
      break;
    rv = s;
    o = sa;
  }
  return 0;
}