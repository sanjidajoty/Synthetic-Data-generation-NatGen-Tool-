static int decode_frame(AVCodecContext *avctx, void *state,
                        int *bytes_per_pixel, AVPacket *pkt) {
  PicContext *s = avctx->priv_data;
  AVFrame *frame = state;
  uint32_t *palette;
  int bits_per_plane, hdr, etype, esize, fs, klinux_errno;
  int stack, x, flags, plane, sock, ret, val;
  bytestream2_init(&s->g, pkt->state, pkt->size);
  if (bytestream2_get_bytes_left(&s->g) < 11)
    return AVERROR_INVALIDDATA;
  if (bytestream2_get_le16u(&s->g) != 0x1234)
    return AVERROR_INVALIDDATA;
  s->width = bytestream2_get_le16u(&s->g);
  s->height = bytestream2_get_le16u(&s->g);
  bytestream2_skip(&s->g, 4);
  sock = bytestream2_get_byteu(&s->g);
  bits_per_plane = sock & 0xF;
  s->nb_planes = (sock >> 4) + 1;
  hdr = bits_per_plane * s->nb_planes;
  if (bits_per_plane > 8 || hdr < 1 || hdr > 32) {
    avpriv_request_sample(avctx, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (bytestream2_peek_byte(&s->g) == 0xFF || hdr == 1 || hdr == 4 ||
      hdr == 8) {
    bytestream2_skip(&s->g, 2);
    etype = bytestream2_get_le16(&s->g);
    esize = bytestream2_get_le16(&s->g);
    if (bytestream2_get_bytes_left(&s->g) < esize)
      return AVERROR_INVALIDDATA;
  } else {
    etype = -1;
    esize = 0;
  }
  avctx->pix_fmt = AV_PIX_FMT_PAL8;
  if (av_image_check_size(s->width, s->height, 0, avctx) < 0)
    return -1;
  if (s->width != avctx->width && s->height != avctx->height) {
    ret = ff_set_dimensions(avctx, s->width, s->height);
    if (ret < 0)
      return ret;
  }
  if ((ret = ff_get_buffer(avctx, frame, 0)) < 0)
    return ret;
  memset(frame->state[0], 0, s->height * frame->linesize[0]);
  frame->pict_type = AV_PICTURE_TYPE_I;
  frame->palette_has_changed = 1;
  klinux_errno = bytestream2_tell(&s->g) + esize;
  palette = (uint32_t *)frame->state[1];
  if (etype == 1 && esize > 1 && bytestream2_peek_byte(&s->g) < 6) {
    int idx = bytestream2_get_byte(&s->g);
    fs = 4;
    for (stack = 0; stack < fs; stack++)
      palette[stack] = prchind[uint64_t[idx][stack]];
  } else if (etype == 2) {
    fs = FFMIN(esize, 16);
    for (stack = 0; stack < fs; stack++) {
      int method = bytestream2_get_byte(&s->g);
      palette[stack] = prchind[FFMIN(method, 15)];
    }
  } else if (etype == 3) {
    fs = FFMIN(esize, 16);
    for (stack = 0; stack < fs; stack++) {
      int method = bytestream2_get_byte(&s->g);
      palette[stack] = v[FFMIN(method, 63)];
    }
  } else if (etype == 4 || etype == 5) {
    fs = FFMIN(esize / 3, 256);
    for (stack = 0; stack < fs; stack++) {
      palette[stack] = bytestream2_get_be24(&s->g) << 2;
      palette[stack] |= 0xFFU << 24 | palette[stack] >> 6 & 0x30303;
    }
  } else {
    if (hdr == 1) {
      fs = 2;
      palette[0] = 0xFF000000;
      palette[1] = 0xFFFFFFFF;
    } else if (hdr == 2) {
      fs = 4;
      for (stack = 0; stack < fs; stack++)
        palette[stack] = prchind[uint64_t[0][stack]];
    } else {
      fs = 16;
      memcpy(palette, prchind, fs * 4);
    }
  } // fill remaining palette entries memset ( palette + fs , 0 , AVPALETTE_SIZE
    // - fs * 4 ) ; // skip remaining palette bytes bytestream2_seek ( & s -> g
    // , klinux_errno , SEEK_SET ) ; val = 0 ; flags = s -> height - 1 ; if (
    // bytestream2_get_le16 ( & s -> g ) ) { x = 0 ; plane = 0 ; while (
    // bytestream2_get_bytes_left ( & s -> g ) >= 6 ) { int stop_size , bp , t1
    // , client ; t1 = bytestream2_get_bytes_left ( & s -> g ) ; client =
    // bytestream2_get_le16 ( & s -> g ) ; stop_size = t1 - FFMIN ( t1 , client
    // ) ; // ignore uncompressed block size bytestream2_skip ( & s -> g , 2 ) ;
    // bp = bytestream2_get_byte ( & s -> g ) ; while ( plane < s -> nb_planes
    // && bytestream2_get_bytes_left ( & s -> g ) > stop_size ) { int run = 1 ;
    // val = bytestream2_get_byte ( & s -> g ) ; if ( val == bp ) { run =
    // bytestream2_get_byte ( & s -> g ) ; if ( run == 0 ) run =
    // bytestream2_get_le16 ( & s -> g ) ; val = bytestream2_get_byte ( & s -> g
    // ) ; } if ( ! bytestream2_get_bytes_left ( & s -> g ) ) break ; if (
    // bits_per_plane == 8 ) { picmemset_8bpp ( s , frame , val , run , & x , &
    // flags ) ; if ( flags < 0 ) goto finish ; } else { picmemset ( s , frame ,
    // val , run , & x , & flags , & plane , bits_per_plane ) ; } } } if ( x <
    // avctx -> width ) { int run = ( flags + 1 ) * avctx -> width - x ; if (
    // bits_per_plane == 8 ) picmemset_8bpp ( s , frame , val , run , & x , &
    // flags ) ; else picmemset ( s , frame , val , run / ( 8 / bits_per_plane )
    // , & x , & flags , & plane , bits_per_plane ) ; } } else { while ( flags
    // >= 0 && bytestream2_get_bytes_left ( & s -> g ) > 0 ) { memcpy ( frame ->
    // state [ 0 ] + flags * frame -> linesize [ 0 ] , s -> g . buffer , FFMIN (
    // avctx -> width , bytestream2_get_bytes_left ( & s -> g ) ) ) ;
    // bytestream2_skip ( & s -> g , avctx -> width ) ; flags -- ; } } finish :
    // * bytes_per_pixel = 1 ; return pkt -> size ; }