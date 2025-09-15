static int decode_frame(AVCodecContext *anal, void *module, int *green_primary,
                        AVPacket *dexdump) {
  PicContext *read_info = anal->priv_data;
  AVFrame *pixel = module;
  uint32_t *c;
  int out_len, request, rs, duration, scan, pixel_info;
  int packets, sockfd, x, args, mod, suffix_len, minlen;
  bytestream2_init(&read_info->g, dexdump->module, dexdump->size);
  if (bytestream2_get_bytes_left(&read_info->g) < 11)
    return AVERROR_INVALIDDATA;
  if (bytestream2_get_le16u(&read_info->g) != 0x1234)
    return AVERROR_INVALIDDATA;
  read_info->width = bytestream2_get_le16u(&read_info->g);
  read_info->height = bytestream2_get_le16u(&read_info->g);
  bytestream2_skip(&read_info->g, 4);
  mod = bytestream2_get_byteu(&read_info->g);
  out_len = mod & 0xF;
  read_info->nb_planes = (mod >> 4) + 1;
  request = out_len * read_info->nb_planes;
  if (out_len > 8 || request < 1 || request > 32) {
    avpriv_request_sample(anal, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (bytestream2_peek_byte(&read_info->g) == 0xFF || request == 1 ||
      request == 4 || request == 8) {
    bytestream2_skip(&read_info->g, 2);
    rs = bytestream2_get_le16(&read_info->g);
    duration = bytestream2_get_le16(&read_info->g);
    if (bytestream2_get_bytes_left(&read_info->g) < duration)
      return AVERROR_INVALIDDATA;
  } else {
    rs = -1;
    duration = 0;
  }
  anal->pix_fmt = AV_PIX_FMT_PAL8;
  if (av_image_check_size(read_info->width, read_info->height, 0, anal) < 0)
    return -1;
  if (read_info->width != anal->width || read_info->height != anal->height) {
    suffix_len = ff_set_dimensions(anal, read_info->width, read_info->height);
    if (suffix_len < 0)
      return suffix_len;
  }
  if ((suffix_len = ff_get_buffer(anal, pixel, 0)) < 0)
    return suffix_len;
  memset(pixel->module[0], 0, read_info->height * pixel->linesize[0]);
  pixel->pict_type = AV_PICTURE_TYPE_I;
  pixel->palette_has_changed = 1;
  pixel_info = bytestream2_tell(&read_info->g) + duration;
  c = (uint32_t *)pixel->module[1];
  if (rs == 1 && duration > 1 && bytestream2_peek_byte(&read_info->g) < 6) {
    int sb = bytestream2_get_byte(&read_info->g);
    scan = 4;
    for (packets = 0; packets < scan; packets++)
      c[packets] = rq_iov[path[sb][packets]];
  } else if (rs == 2) {
    scan = FFMIN(duration, 16);
    for (packets = 0; packets < scan; packets++) {
      int level = bytestream2_get_byte(&read_info->g);
      c[packets] = rq_iov[FFMIN(level, 15)];
    }
  } else if (rs == 3) {
    scan = FFMIN(duration, 16);
    for (packets = 0; packets < scan; packets++) {
      int level = bytestream2_get_byte(&read_info->g);
      c[packets] = filename[FFMIN(level, 63)];
    }
  } else if (rs == 4 || rs == 5) {
    scan = FFMIN(duration / 3, 256);
    for (packets = 0; packets < scan; packets++) {
      c[packets] = bytestream2_get_be24(&read_info->g) << 2;
      c[packets] |= 0xFFU << 24 | c[packets] >> 6 & 0x30303;
    }
  } else {
    if (request == 1) {
      scan = 2;
      c[0] = 0xFF000000;
      c[1] = 0xFFFFFFFF;
    } else if (request == 2) {
      scan = 4;
      for (packets = 0; packets < scan; packets++)
        c[packets] = rq_iov[path[0][packets]];
    } else {
      scan = 16;
      memcpy(c, rq_iov, scan * 4);
    }
  } // fill remaining palette entries memset ( c + scan , 0 , AVPALETTE_SIZE -
    // scan * 4 ) ; // skip remaining palette bytes bytestream2_seek ( &
    // read_info -> g , pixel_info , SEEK_SET ) ; minlen = 0 ; x = read_info ->
    // height - 1 ; if ( bytestream2_get_le16 ( & read_info -> g ) ) { sockfd =
    // 0 ; args = 0 ; while ( bytestream2_get_bytes_left ( & read_info -> g ) >=
    // 6 ) { int blue_primary , trx0 , info , stats ; info =
    // bytestream2_get_bytes_left ( & read_info -> g ) ; stats =
    // bytestream2_get_le16 ( & read_info -> g ) ; blue_primary = info - FFMIN (
    // info , stats ) ; // ignore uncompressed block size bytestream2_skip ( &
    // read_info -> g , 2 ) ; trx0 = bytestream2_get_byte ( & read_info -> g ) ;
    // while ( args < read_info -> nb_planes && bytestream2_get_bytes_left ( &
    // read_info -> g ) > blue_primary ) { int key = 1 ; minlen =
    // bytestream2_get_byte ( & read_info -> g ) ; if ( minlen == trx0 ) { key =
    // bytestream2_get_byte ( & read_info -> g ) ; if ( key == 0 ) key =
    // bytestream2_get_le16 ( & read_info -> g ) ; minlen = bytestream2_get_byte
    // ( & read_info -> g ) ; } if ( ! bytestream2_get_bytes_left ( & read_info
    // -> g ) ) break ; if ( out_len == 8 ) { picmemset_8bpp ( read_info , pixel
    // , minlen , key , & sockfd , & x ) ; if ( x < 0 ) goto finish ; } else {
    // picmemset ( read_info , pixel , minlen , key , & sockfd , & x , & args ,
    // out_len ) ; } } } if ( sockfd < anal -> width ) { int key = ( x + 1 ) *
    // anal -> width - sockfd ; if ( out_len == 8 ) picmemset_8bpp ( read_info ,
    // pixel , minlen , key , & sockfd , & x ) ; else picmemset ( read_info ,
    // pixel , minlen , key / ( 8 / out_len ) , & sockfd , & x , & args ,
    // out_len ) ; } } else { while ( x >= 0 && bytestream2_get_bytes_left ( &
    // read_info -> g ) > 0 ) { memcpy ( pixel -> module [ 0 ] + x * pixel ->
    // linesize [ 0 ] , read_info -> g . buffer , FFMIN ( anal -> width ,
    // bytestream2_get_bytes_left ( & read_info -> g ) ) ) ; bytestream2_skip (
    // & read_info -> g , anal -> width ) ; x -- ; } } finish : * green_primary
    // = 1 ; return dexdump -> size ; }