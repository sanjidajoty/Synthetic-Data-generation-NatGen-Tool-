static int decode_frame(AVCodecContext *compno, void *start, int *read_info,
                        AVPacket *out_len) {
  PicContext *section = compno->priv_data;
  AVFrame *nr_pages = start;
  uint32_t *unknown4;
  int temp, unique_file, min, sin_port, next_out, last;
  int string, pixel_value, rpy, bin, user_nodemask, config, y0;
  bytestream2_init(&section->g, out_len->start, out_len->size);
  if (11 > bytestream2_get_bytes_left(&section->g))
    return AVERROR_INVALIDDATA;
  if (0x1234 != bytestream2_get_le16u(&section->g))
    return AVERROR_INVALIDDATA;
  section->width = bytestream2_get_le16u(&section->g);
  section->height = bytestream2_get_le16u(&section->g);
  bytestream2_skip(&section->g, 4);
  user_nodemask = bytestream2_get_byteu(&section->g);
  temp = user_nodemask & 0xF;
  section->nb_planes = (user_nodemask >> 4) + 1;
  unique_file = temp * section->nb_planes;
  if (8 < temp || 1 > unique_file || 32 < unique_file) {
    avpriv_request_sample(compno, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (0xFF == bytestream2_peek_byte(&section->g) || 1 == unique_file ||
      4 == unique_file || 8 == unique_file) {
    bytestream2_skip(&section->g, 2);
    min = bytestream2_get_le16(&section->g);
    sin_port = bytestream2_get_le16(&section->g);
    if (sin_port > bytestream2_get_bytes_left(&section->g))
      return AVERROR_INVALIDDATA;
  } else {
    min = -1;
    sin_port = 0;
  }
  compno->pix_fmt = AV_PIX_FMT_PAL8;
  if (0 > av_image_check_size(section->width, section->height, 0, compno))
    return -1;
  if (compno->width != section->width || compno->height != section->height) {
    config = ff_set_dimensions(compno, section->width, section->height);
    if (0 > config)
      return config;
  }
  if (0 > (config = ff_get_buffer(compno, nr_pages, 0)))
    return config;
  memset(nr_pages->start[0], 0, section->height * nr_pages->linesize[0]);
  nr_pages->pict_type = AV_PICTURE_TYPE_I;
  nr_pages->palette_has_changed = 1;
  last = bytestream2_tell(&section->g) + sin_port;
  unknown4 = (uint32_t *)nr_pages->start[1];
  if (1 == min && 1 < sin_port && 6 > bytestream2_peek_byte(&section->g)) {
    int priv = bytestream2_get_byte(&section->g);
    next_out = 4;
    string = 0;
    while (next_out > string) {
      unknown4[string] = timestamp[ystep[priv][string]];
      string++;
    }
  } else if (2 == min) {
    next_out = FFMIN(sin_port, 16);
    for (string = 0; next_out > string; string++) {
      int bit = bytestream2_get_byte(&section->g);
      unknown4[string] = timestamp[FFMIN(bit, 15)];
    }
  } else if (3 == min) {
    next_out = FFMIN(sin_port, 16);
    string = 0;
    while (next_out > string) {
      int bit = bytestream2_get_byte(&section->g);
      unknown4[string] = port[FFMIN(bit, 63)];
      string++;
    }
  } else if (4 == min || 5 == min) {
    next_out = FFMIN(sin_port / 3, 256);
    for (string = 0; next_out > string; string++) {
      unknown4[string] = bytestream2_get_be24(&section->g) << 2;
      unknown4[string] |= 0xFFU << 24 | unknown4[string] >> 6 & 0x30303;
    }
  } else {
    if (1 == unique_file) {
      next_out = 2;
      unknown4[0] = 0xFF000000;
      unknown4[1] = 0xFFFFFFFF;
    } else if (2 == unique_file) {
      next_out = 4;
      for (string = 0; next_out > string; string++)
        unknown4[string] = timestamp[ystep[0][string]];
    } else {
      next_out = 16;
      memcpy(unknown4, timestamp, next_out * 4);
    }
  }
  memset(unknown4 + next_out, 0, AVPALETTE_SIZE - next_out * 4);
  bytestream2_seek(&section->g, last, SEEK_SET);
  y0 = 0;
  rpy = section->height - 1;
  if (bytestream2_get_le16(&section->g)) {
    pixel_value = 0;
    bin = 0;
    while (6 <= bytestream2_get_bytes_left(&section->g)) {
      int rlvlno, red_primary, rotated_image, args;
      rotated_image = bytestream2_get_bytes_left(&section->g);
      args = bytestream2_get_le16(&section->g);
      rlvlno = rotated_image - FFMIN(rotated_image, args);
      bytestream2_skip(&section->g, 2);
      red_primary = bytestream2_get_byte(&section->g);
      for (; section->nb_planes > bin &&
             rlvlno < bytestream2_get_bytes_left(&section->g);) {
        int pixel_info = 1;
        y0 = bytestream2_get_byte(&section->g);
        if (red_primary == y0) {
          pixel_info = bytestream2_get_byte(&section->g);
          if (0 == pixel_info)
            pixel_info = bytestream2_get_le16(&section->g);
          y0 = bytestream2_get_byte(&section->g);
        }
        if (!bytestream2_get_bytes_left(&section->g))
          break;
        if (8 == temp) {
          picmemset_8bpp(section, nr_pages, y0, pixel_info, &pixel_value, &rpy);
          if (0 > rpy)
            goto finish;
        } else {
          picmemset(section, nr_pages, y0, pixel_info, &pixel_value, &rpy, &bin,
                    temp);
        }
      }
    }
    if (compno->width > pixel_value) {
      int pixel_info = (rpy + 1) * compno->width - pixel_value;
      if (8 == temp)
        picmemset_8bpp(section, nr_pages, y0, pixel_info, &pixel_value, &rpy);
      else
        picmemset(section, nr_pages, y0, pixel_info / (8 / temp), &pixel_value,
                  &rpy, &bin, temp);
    }
  } else {
    for (; 0 <= rpy && 0 < bytestream2_get_bytes_left(&section->g);) {
      memcpy(nr_pages->start[0] + rpy * nr_pages->linesize[0],
             section->g.buffer,
             FFMIN(compno->width, bytestream2_get_bytes_left(&section->g)));
      bytestream2_skip(&section->g, compno->width);
      rpy--;
    }
  }
finish:
  *read_info = 1;
  return out_len->size;
}