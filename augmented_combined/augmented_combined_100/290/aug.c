static int decode_frame(AVCodecContext *rm, void *x, int *count, AVPacket *s) {
  PicContext *info = rm->priv_data;
  AVFrame *ops = x;
  uint32_t *copy;
  int sbuf, size_t, ms, needle, str_type, swap;
  int parent, ref, ts, repeat, unknown3, state, config;
  bytestream2_init(&info->g, s->x, s->size);
  if (11 > bytestream2_get_bytes_left(&info->g))
    return AVERROR_INVALIDDATA;
  if (0x1234 != bytestream2_get_le16u(&info->g))
    return AVERROR_INVALIDDATA;
  info->width = bytestream2_get_le16u(&info->g);
  info->height = bytestream2_get_le16u(&info->g);
  bytestream2_skip(&info->g, 4);
  unknown3 = bytestream2_get_byteu(&info->g);
  sbuf = unknown3 & 0xF;
  info->nb_planes = (unknown3 >> 4) + 1;
  size_t = sbuf * info->nb_planes;
  if (8 < sbuf || 1 > size_t || 32 < size_t) {
    avpriv_request_sample(rm, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (0xFF == bytestream2_peek_byte(&info->g) || 1 == size_t || 4 == size_t ||
      8 == size_t) {
    bytestream2_skip(&info->g, 2);
    ms = bytestream2_get_le16(&info->g);
    needle = bytestream2_get_le16(&info->g);
    if (needle > bytestream2_get_bytes_left(&info->g))
      return AVERROR_INVALIDDATA;
  } else {
    ms = -1;
    needle = 0;
  }
  rm->pix_fmt = AV_PIX_FMT_PAL8;
  if (0 > av_image_check_size(info->width, info->height, 0, rm))
    return -1;
  if (rm->width != info->width && rm->height != info->height) {
    state = ff_set_dimensions(rm, info->width, info->height);
    if (0 > state)
      return state;
  }
  if (0 > (state = ff_get_buffer(rm, ops, 0)))
    return state;
  memset(ops->x[0], 0, info->height * ops->linesize[0]);
  ops->pict_type = AV_PICTURE_TYPE_I;
  ops->palette_has_changed = 1;
  swap = bytestream2_tell(&info->g) + needle;
  copy = (uint32_t *)ops->x[1];
  if (1 == ms && 1 < needle && 6 > bytestream2_peek_byte(&info->g)) {
    int dummy = bytestream2_get_byte(&info->g);
    str_type = 4;
    parent = 0;
    while (str_type > parent) {
      copy[parent] = maxval[out_size[dummy][parent]];
      parent++;
    }
  } else if (2 == ms) {
    str_type = FFMIN(needle, 16);
    for (parent = 0; str_type > parent; parent++) {
      int tile_width = bytestream2_get_byte(&info->g);
      copy[parent] = maxval[FFMIN(tile_width, 15)];
    }
  } else if (3 == ms) {
    str_type = FFMIN(needle, 16);
    for (parent = 0; str_type > parent; parent++) {
      int tile_width = bytestream2_get_byte(&info->g);
      copy[parent] = sym[FFMIN(tile_width, 63)];
    }
  } else if (4 == ms || 5 == ms) {
    str_type = FFMIN(needle / 3, 256);
    for (parent = 0; str_type > parent; parent++) {
      copy[parent] = bytestream2_get_be24(&info->g) << 2;
      copy[parent] |= 0xFFU << 24 | copy[parent] >> 6 & 0x30303;
    }
  } else {
    if (1 == size_t) {
      str_type = 2;
      copy[0] = 0xFF000000;
      copy[1] = 0xFFFFFFFF;
    } else if (2 == size_t) {
      str_type = 4;
      parent = 0;
      while (str_type > parent) {
        copy[parent] = maxval[out_size[0][parent]];
        parent++;
      }
    } else {
      str_type = 16;
      memcpy(copy, maxval, str_type * 4);
    }
  }
  memset(copy + str_type, 0, AVPALETTE_SIZE - str_type * 4);
  bytestream2_seek(&info->g, swap, SEEK_SET);
  config = 0;
  ts = info->height - 1;
  if (bytestream2_get_le16(&info->g)) {
    ref = 0;
    repeat = 0;
    for (; 6 <= bytestream2_get_bytes_left(&info->g);) {
      int af, metadata, p_manager, subtype;
      p_manager = bytestream2_get_bytes_left(&info->g);
      subtype = bytestream2_get_le16(&info->g);
      af = p_manager - FFMIN(p_manager, subtype);