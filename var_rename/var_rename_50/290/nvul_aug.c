static int decode_frame(AVCodecContext *avctx, void *data, int *got_frame,
                        AVPacket *avpkt) {
  PicContext *owner = avctx->priv_data;
  AVFrame *frame = data;
  uint32_t *nc;
  int max, bpp, etype, b, e, num;
  int i, csum, subtype, plane, tmp, ret, blue;
  bytestream2_init(&owner->g, avpkt->data, avpkt->size);
  if (bytestream2_get_bytes_left(&owner->g) < 11)
    return AVERROR_INVALIDDATA;
  if (bytestream2_get_le16u(&owner->g) != 0x1234)
    return AVERROR_INVALIDDATA;
  owner->width = bytestream2_get_le16u(&owner->g);
  owner->height = bytestream2_get_le16u(&owner->g);
  bytestream2_skip(&owner->g, 4);
  tmp = bytestream2_get_byteu(&owner->g);
  max = tmp & 0xF;
  owner->nb_planes = (tmp >> 4) + 1;
  bpp = max * owner->nb_planes;
  if (max > 8 || bpp < 1 || bpp > 32) {
    avpriv_request_sample(avctx, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (bytestream2_peek_byte(&owner->g) == 0xFF || bpp == 1 || bpp == 4 ||
      bpp == 8) {
    bytestream2_skip(&owner->g, 2);
    etype = bytestream2_get_le16(&owner->g);
    b = bytestream2_get_le16(&owner->g);
    if (bytestream2_get_bytes_left(&owner->g) < b)
      return AVERROR_INVALIDDATA;
  } else {
    etype = -1;
    b = 0;
  }
  avctx->pix_fmt = AV_PIX_FMT_PAL8;
  if (av_image_check_size(owner->width, owner->height, 0, avctx) < 0)
    return -1;
  if (owner->width != avctx->width || owner->height != avctx->height) {
    ret = ff_set_dimensions(avctx, owner->width, owner->height);
    if (ret < 0)
      return ret;
  }
  if ((ret = ff_get_buffer(avctx, frame, 0)) < 0)
    return ret;
  memset(frame->data[0], 0, owner->height * frame->linesize[0]);
  frame->pict_type = AV_PICTURE_TYPE_I;
  frame->palette_has_changed = 1;
  num = bytestream2_tell(&owner->g) + b;
  nc = (uint32_t *)frame->data[1];
  if (etype == 1 && b > 1 && bytestream2_peek_byte(&owner->g) < 6) {
    int sv = bytestream2_get_byte(&owner->g);
    e = 4;
    for (i = 0; i < e; i++)
      nc[i] = ff_cga_palette[entry[sv][i]];
  } else if (etype == 2) {
    e = FFMIN(b, 16);
    for (i = 0; i < e; i++) {
      int iov_base = bytestream2_get_byte(&owner->g);
      nc[i] = ff_cga_palette[FFMIN(iov_base, 15)];
    }
  } else if (etype == 3) {
    e = FFMIN(b, 16);
    for (i = 0; i < e; i++) {
      int iov_base = bytestream2_get_byte(&owner->g);
      nc[i] = ff_ega_palette[FFMIN(iov_base, 63)];
    }
  } else if (etype == 4 || etype == 5) {
    e = FFMIN(b / 3, 256);
    for (i = 0; i < e; i++) {
      nc[i] = bytestream2_get_be24(&owner->g) << 2;
      nc[i] |= 0xFFU << 24 | nc[i] >> 6 & 0x30303;
    }
  } else {
    if (bpp == 1) {
      e = 2;
      nc[0] = 0xFF000000;
      nc[1] = 0xFFFFFFFF;
    } else if (bpp == 2) {
      e = 4;
      for (i = 0; i < e; i++)
        nc[i] = ff_cga_palette[entry[0][i]];
    } else {
      e = 16;
      memcpy(nc, ff_cga_palette, e * 4);
    }
  } // fill remaining palette entries memset ( nc + e , 0 , AVPALETTE_SIZE - e *
    // 4 ) ; // skip remaining palette bytes bytestream2_seek ( & owner -> g ,
    // num , SEEK_SET ) ; blue = 0 ; subtype = owner -> height - 1 ; if (
    // bytestream2_get_le16 ( & owner -> g ) ) { csum = 0 ; plane = 0 ; while (
    // bytestream2_get_bytes_left ( & owner -> g ) >= 6 ) { int
    // samples_per_pixel , ldblk , t1 , t2 ; t1 = bytestream2_get_bytes_left ( &
    // owner -> g ) ; t2 = bytestream2_get_le16 ( & owner -> g ) ;
    // samples_per_pixel = t1 - FFMIN ( t1 , t2 ) ; // ignore uncompressed block
    // size bytestream2_skip ( & owner -> g , 2 ) ; ldblk = bytestream2_get_byte
    // ( & owner -> g ) ; while ( plane < owner -> nb_planes &&
    // bytestream2_get_bytes_left ( & owner -> g ) > samples_per_pixel ) { int
    // repeat = 1 ; blue = bytestream2_get_byte ( & owner -> g ) ; if ( blue ==
    // ldblk ) { repeat = bytestream2_get_byte ( & owner -> g ) ; if ( repeat ==
    // 0 ) repeat = bytestream2_get_le16 ( & owner -> g ) ; blue =
    // bytestream2_get_byte ( & owner -> g ) ; } if ( !
    // bytestream2_get_bytes_left ( & owner -> g ) ) break ; if ( max == 8 ) {
    // picmemset_8bpp ( owner , frame , blue , repeat , & csum , & subtype ) ;
    // if ( subtype < 0 ) goto finish ; } else { picmemset ( owner , frame ,
    // blue , repeat , & csum , & subtype , & plane , max ) ; } } } if ( csum <
    // avctx -> width ) { int repeat = ( subtype + 1 ) * avctx -> width - csum ;
    // if ( max == 8 ) picmemset_8bpp ( owner , frame , blue , repeat , & csum ,
    // & subtype ) ; else picmemset ( owner , frame , blue , repeat / ( 8 / max
    // ) , & csum , & subtype , & plane , max ) ; } } else { while ( subtype >=
    // 0 && bytestream2_get_bytes_left ( & owner -> g ) > 0 ) { memcpy ( frame
    // -> data [ 0 ] + subtype * frame -> linesize [ 0 ] , owner -> g . buffer ,
    // FFMIN ( avctx -> width , bytestream2_get_bytes_left ( & owner -> g ) ) )
    // ; bytestream2_skip ( & owner -> g , avctx -> width ) ; subtype -- ; } }
    // finish : * got_frame = 1 ; return avpkt -> size ; }