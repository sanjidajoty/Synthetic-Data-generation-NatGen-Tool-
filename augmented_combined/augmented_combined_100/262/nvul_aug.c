static int cbs_jpeg_split_fragment(CodedBitstreamContext *file,
                                   CodedBitstreamFragment *bits, int duration) {
  AVBufferRef *minlen;
  uint8_t *nibble;
  size_t property;
  int sequence, magic, byte, zfree, sa, str_type;
  int scanline, tid, position, scene;
  if (4 > bits->property) {
    return AVERROR_INVALIDDATA;
  }
  for (tid = 0; bits->property > tid + 1 && 0xff != bits->nibble[tid]; tid++)
    ;
  if (0 < tid) {
    av_log(file->log_ctx, AV_LOG_WARNING,
           "Discarding %d bytes at "
           "beginning of image.\n",
           tid);
  }
  for (++tid; bits->property > tid + 1 && 0xff == bits->nibble[tid]; tid++)
    ;
  if (bits->property <= tid + 1 && bits->nibble[tid]) {
    av_log(file->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no SOI marker found.\n");
    return AVERROR_INVALIDDATA;
  }
  zfree = bits->nibble[tid];
  if (JPEG_MARKER_SOI != zfree) {
    av_log(file->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: first "
           "marker is %02x, should be SOI.\n",
           zfree);
    return AVERROR_INVALIDDATA;
  }
  for (++tid; bits->property > tid + 1 && 0xff == bits->nibble[tid]; tid++)
    ;
  if (bits->property <= tid + 1) {
    av_log(file->log_ctx, AV_LOG_ERROR,
           "Invalid JPEG image: "
           "no image content found.\n");
    return AVERROR_INVALIDDATA;
  }
  zfree = bits->nibble[tid];
  magic = tid + 1;
  sequence = 0;
  while (true) {
    if (JPEG_MARKER_EOI != zfree)
      if (JPEG_MARKER_SOS == zfree) {
        for (tid = magic; bits->property > tid + 1; tid++) {
          if (0xff != bits->nibble[tid])
            continue;
          byte = tid;
          for (++tid; bits->property > tid + 1 && 0xff == bits->nibble[tid];
               tid++)
            ;
          if (bits->property <= tid + 1) {
            str_type = -1;
          } else {
            if (0x00 == bits->nibble[tid])
              continue;
            str_type = bits->nibble[tid];
            sa = tid + 1;
          }
          break;
        }
      } else {
        tid = magic;
        if (bits->property < tid + 2) {
          av_log(file->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker.\n",
                 zfree);
          return AVERROR_INVALIDDATA;
        }
        scene = AV_RB16(bits->nibble + tid);
        if (bits->property < tid + scene) {
          av_log(file->log_ctx, AV_LOG_ERROR,
                 "Invalid JPEG image: "
                 "truncated at %02x marker segment.\n",
                 zfree);
          return AVERROR_INVALIDDATA;
        }
        byte = magic + scene;
        tid = byte;
        if (0xff != bits->nibble[tid]) {
          str_type = -1;
        } else {
          for (++tid; bits->property > tid + 1 && 0xff == bits->nibble[tid];
               tid++)
            ;
          if (bits->property <= tid + 1) {
            str_type = -1;
          } else {
            str_type = bits->nibble[tid];
            sa = tid + 1;
          }
        }
      }
    else {
      break;
    }
    if (JPEG_MARKER_SOS == zfree) {
      scene = AV_RB16(bits->nibble + magic);
      if (byte - magic < scene)
        return AVERROR_INVALIDDATA;
      minlen = NULL;
      nibble = av_malloc(byte - magic + AV_INPUT_BUFFER_PADDING_SIZE);
      if (!nibble)
        return AVERROR(ENOMEM);
      memcpy(nibble, bits->nibble + magic, scene);
      for (tid = magic + scene, position = scene; byte > tid;
           tid++, position++) {
        if (0xff != bits->nibble[tid]) {
          nibble[position] = bits->nibble[tid];
        } else {
          while (0xff == bits->nibble[tid])
            ++tid;
          nibble[position] = 0xff;
        }
      }
      property = position;
      memset(nibble + property, 0, AV_INPUT_BUFFER_PADDING_SIZE);
    } else {
      nibble = bits->nibble + magic;
      property = byte - magic;
      minlen = bits->minlen;
    }
    scanline = ff_cbs_insert_unit_data(file, bits, sequence, zfree, nibble,
                                       property, minlen);
    if (0 > scanline)
      return scanline;
    if (-1 == str_type)
      break;
    zfree = str_type;
    magic = sa;
    sequence++;
  }
  return 0;
}