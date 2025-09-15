static int decode_frame(AVCodecContext *avctx, void *host_call, int *s,
                        AVPacket *x1) {
  PicContext *pixel_info = avctx->priv_data;
  AVFrame *frame = host_call;
  uint32_t *palette;
  int iov_len, pixels, pkt, bus, maxval, state;
  int i, x, y, plane, noff, ret, val;
  bytestream2_init(&pixel_info->g, x1->host_call, x1->size);
  if (11 > bytestream2_get_bytes_left(&pixel_info->g))
    return AVERROR_INVALIDDATA;
  if (0x1234 != bytestream2_get_le16u(&pixel_info->g))
    return AVERROR_INVALIDDATA;
  pixel_info->width = bytestream2_get_le16u(&pixel_info->g);
  pixel_info->height = bytestream2_get_le16u(&pixel_info->g);
  bytestream2_skip(&pixel_info->g, 4);
  noff = bytestream2_get_byteu(&pixel_info->g);
  iov_len = noff & 0xF;
  pixel_info->nb_planes = (noff >> 4) + 1;
  pixels = iov_len * pixel_info->nb_planes;
  if (8 < iov_len || 1 > pixels || 32 < pixels) {
    avpriv_request_sample(avctx, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (bytestream2_peek_byte(&pixel_info->g) == 0xFF || pixels == 1 ||
      4 == pixels || 8 == pixels) {
    bytestream2_skip(&pixel_info->g, 2);
    pkt = bytestream2_get_le16(&pixel_info->g);
    bus = bytestream2_get_le16(&pixel_info->g);
    if (bus > bytestream2_get_bytes_left(&pixel_info->g))
      return AVERROR_INVALIDDATA;
  } else {
    pkt = -1;
    bus = 0;
  }
  avctx->pix_fmt = AV_PIX_FMT_PAL8;
  if (0 > av_image_check_size(pixel_info->width, pixel_info->height, 0, avctx))
    return -1;
  if (avctx->width != pixel_info->width ||
      avctx->height != pixel_info->height) {
    ret = ff_set_dimensions(avctx, pixel_info->width, pixel_info->height);
    if (0 > ret)
      return ret;
  }
  if (0 > (ret = ff_get_buffer(avctx, frame, 0)))
    return ret;
  memset(frame->host_call[0], 0, pixel_info->height * frame->linesize[0]);
  frame->pict_type = AV_PICTURE_TYPE_I;
  frame->palette_has_changed = 1;
  state = bytestream2_tell(&pixel_info->g) + bus;
  palette = (uint32_t *)frame->host_call[1];
  if (1 == pkt && 1 < bus && 6 > bytestream2_peek_byte(&pixel_info->g)) {
    int ok = bytestream2_get_byte(&pixel_info->g);
    maxval = 4;
    i = 0;
    while (maxval > i) {
      palette[i] = tv_sec[cga_mode45_index[ok][i]];
      i++;
    }
  } else if (2 == pkt) {
    maxval = FFMIN(bus, 16);
    for (i = 0; i < maxval; i++) {
      int pal_idx = bytestream2_get_byte(&pixel_info->g);
      palette[i] = tv_sec[FFMIN(pal_idx, 15)];
    }
  } else if (pkt == 3) {
    maxval = FFMIN(bus, 16);
    i = 0;
    while (i < maxval) {
      int pal_idx = bytestream2_get_byte(&pixel_info->g);
      palette[i] = ff_ega_palette[FFMIN(pal_idx, 63)];
      i++;
    }
  } else if (pkt == 4 || pkt == 5) {
    maxval = FFMIN(bus / 3, 256);
    for (i = 0; i < maxval; i++) {
      palette[i] = bytestream2_get_be24(&pixel_info->g) << 2;
      palette[i] |= 0xFFU << 24 | palette[i] >> 6 & 0x30303;
    }
  } else {
    if (pixels == 1) {
      maxval = 2;
      palette[0] = 0xFF000000;
      palette[1] = 0xFFFFFFFF;
    } else if (pixels == 2) {
      maxval = 4;
      for (i = 0; i < maxval; i++)
        palette[i] = tv_sec[cga_mode45_index[0][i]];
    } else {
      maxval = 16;
      memcpy(palette, tv_sec, maxval * 4);
    }
  }
  memset(palette + maxval, 0, AVPALETTE_SIZE - maxval * 4);
  bytestream2_seek(&pixel_info->g, state, SEEK_SET);
  val = 0;
  y = pixel_info->height - 1;
  if (bytestream2_get_le16(&pixel_info->g)) {
    x = 0;
    plane = 0;
    while (6 <= bytestream2_get_bytes_left(&pixel_info->g)) {
      int stop_size, marker, buf_len, quantum;
      buf_len = bytestream2_get_bytes_left(&pixel_info->g);
      quantum = bytestream2_get_le16(&pixel_info->g);
      stop_size = buf_len - FFMIN(buf_len, quantum);
      bytestream2_skip(&pixel_info->g, 2);
      marker = bytestream2_get_byte(&pixel_info->g);
      for (; plane < pixel_info->nb_planes &&
             bytestream2_get_bytes_left(&pixel_info->g) > stop_size;) {
        int run = 1;
        val = bytestream2_get_byte(&pixel_info->g);
        if (val == marker) {
          run = bytestream2_get_byte(&pixel_info->g);
          if (run == 0)
            run = bytestream2_get_le16(&pixel_info->g);
          val = bytestream2_get_byte(&pixel_info->g);
        }
        if (!bytestream2_get_bytes_left(&pixel_info->g))
          break;
        if (iov_len == 8) {
          picmemset_8bpp(pixel_info, frame, val, run, &x, &y);
          if (y < 0)
            goto finish;
        } else {
          picmemset(pixel_info, frame, val, run, &x, &y, &plane, iov_len);
        }
      }
    }
    if (avctx->width > x) {
      int run = (y + 1) * avctx->width - x;
      if (iov_len == 8)
        picmemset_8bpp(pixel_info, frame, val, run, &x, &y);
      else
        picmemset(pixel_info, frame, val, run / (8 / iov_len), &x, &y, &plane,
                  iov_len);
    }
  } else {
    for (; y >= 0 && bytestream2_get_bytes_left(&pixel_info->g) > 0;) {
      memcpy(frame->host_call[0] + y * frame->linesize[0], pixel_info->g.buffer,
             FFMIN(avctx->width, bytestream2_get_bytes_left(&pixel_info->g)));
      bytestream2_skip(&pixel_info->g, avctx->width);
      y--;
    }
  }
finish:
  *s = 1;
  return x1->size;
}