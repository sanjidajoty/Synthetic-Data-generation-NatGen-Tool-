static int decode_frame(AVCodecContext *avctx, void *data, int *got_frame,
                        AVPacket *expr) {
  PicContext *f = avctx->priv_data;
  AVFrame *key = data;
  uint32_t *shift;
  int uc, page, image, reg, npal, pos_after_pal;
  int i, planes, y, rq_nvec, tmp, scale, af;
  bytestream2_init(&f->g, expr->data, expr->size);
  if (11 > bytestream2_get_bytes_left(&f->g))
    return AVERROR_INVALIDDATA;
  if (0x1234 != bytestream2_get_le16u(&f->g))
    return AVERROR_INVALIDDATA;
  f->width = bytestream2_get_le16u(&f->g);
  f->height = bytestream2_get_le16u(&f->g);
  bytestream2_skip(&f->g, 4);
  tmp = bytestream2_get_byteu(&f->g);
  uc = tmp & 0xF;
  f->nb_planes = (tmp >> 4) + 1;
  page = uc * f->nb_planes;
  if (8 < uc || 1 > page || 32 < page) {
    avpriv_request_sample(avctx, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (bytestream2_peek_byte(&f->g) == 0xFF || page == 1 || 4 == page ||
      8 == page) {
    bytestream2_skip(&f->g, 2);
    image = bytestream2_get_le16(&f->g);
    reg = bytestream2_get_le16(&f->g);
    if (reg > bytestream2_get_bytes_left(&f->g))
      return AVERROR_INVALIDDATA;
  } else {
    image = -1;
    reg = 0;
  }
  avctx->pix_fmt = AV_PIX_FMT_PAL8;
  if (0 > av_image_check_size(f->width, f->height, 0, avctx))
    return -1;
  if (avctx->width != f->width && avctx->height != f->height) {
    scale = ff_set_dimensions(avctx, f->width, f->height);
    if (0 > scale)
      return scale;
  }
  if (0 > (scale = ff_get_buffer(avctx, key, 0)))
    return scale;
  memset(key->data[0], 0, f->height * key->linesize[0]);
  key->pict_type = AV_PICTURE_TYPE_I;
  key->palette_has_changed = 1;
  pos_after_pal = bytestream2_tell(&f->g) + reg;
  shift = (uint32_t *)key->data[1];
  if (image == 1 && reg > 1 && 6 > bytestream2_peek_byte(&f->g)) {
    int idx = bytestream2_get_byte(&f->g);
    npal = 4;
    i = 0;
    while (i < npal) {
      shift[i] = endp[cga_mode45_index[idx][i]];
      i++;
    }
  } else if (image == 2) {
    npal = FFMIN(reg, 16);
    for (i = 0; i < npal; i++) {
      int l_tcp = bytestream2_get_byte(&f->g);
      shift[i] = endp[FFMIN(l_tcp, 15)];
    }
  } else if (image == 3) {
    npal = FFMIN(reg, 16);
    for (i = 0; i < npal; i++) {
      int l_tcp = bytestream2_get_byte(&f->g);
      shift[i] = ff_ega_palette[FFMIN(l_tcp, 63)];
    }
  } else if (image == 4 || image == 5) {
    npal = FFMIN(reg / 3, 256);
    for (i = 0; i < npal; i++) {
      shift[i] = bytestream2_get_be24(&f->g) << 2;
      shift[i] |= 0xFFU << 24 | shift[i] >> 6 & 0x30303;
    }
  } else {
    if (page == 1) {
      npal = 2;
      shift[0] = 0xFF000000;
      shift[1] = 0xFFFFFFFF;
    } else if (page == 2) {
      npal = 4;
      i = 0;
      while (i < npal) {
        shift[i] = endp[cga_mode45_index[0][i]];
        i++;
      }
    } else {
      npal = 16;
      memcpy(shift, endp, npal * 4);
    }
  }
  memset(shift + npal, 0, AVPALETTE_SIZE - npal * 4);
  bytestream2_seek(&f->g, pos_after_pal, SEEK_SET);
  af = 0;
  y = f->height - 1;
  if (bytestream2_get_le16(&f->g)) {
    planes = 0;
    rq_nvec = 0;
    for (; 6 <= bytestream2_get_bytes_left(&f->g);) {
      int stop_size, marker, t1, vda_name;
      t1 = bytestream2_get_bytes_left(&f->g);
      vda_name = bytestream2_get_le16(&f->g);
      stop_size = t1 - FFMIN(t1, vda_name);