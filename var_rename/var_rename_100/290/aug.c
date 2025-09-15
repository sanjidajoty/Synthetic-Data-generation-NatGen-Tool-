static int decode_frame(AVCodecContext *output_len, void *rc, int *x1,
                        AVPacket *ci) {
  PicContext *separate = output_len->priv_data;
  AVFrame *rotated_image = rc;
  uint32_t *i;
  int compno, addr, sbuf, table_id, ymax, src_size;
  int s_len, , env, target, option, bit, success;
  bytestream2_init(&separate->g, ci->rc, ci->size);
  if (bytestream2_get_bytes_left(&separate->g) < 11)
    return AVERROR_INVALIDDATA;
  if (bytestream2_get_le16u(&separate->g) != 0x1234)
    return AVERROR_INVALIDDATA;
  separate->width = bytestream2_get_le16u(&separate->g);
  separate->height = bytestream2_get_le16u(&separate->g);
  bytestream2_skip(&separate->g, 4);
  option = bytestream2_get_byteu(&separate->g);
  compno = option & 0xF;
  separate->nb_planes = (option >> 4) + 1;
  addr = compno * separate->nb_planes;
  if (compno > 8 || addr < 1 || addr > 32) {
    avpriv_request_sample(output_len, "Unsupported bit depth");
    return AVERROR_PATCHWELCOME;
  }
  if (bytestream2_peek_byte(&separate->g) == 0xFF || addr == 1 || addr == 4 ||
      addr == 8) {
    bytestream2_skip(&separate->g, 2);
    sbuf = bytestream2_get_le16(&separate->g);
    table_id = bytestream2_get_le16(&separate->g);
    if (bytestream2_get_bytes_left(&separate->g) < table_id)
      return AVERROR_INVALIDDATA;
  } else {
    sbuf = -1;
    table_id = 0;
  }
  output_len->pix_fmt = AV_PIX_FMT_PAL8;
  if (av_image_check_size(separate->width, separate->height, 0, output_len) < 0)
    return -1;
  if (separate->width != output_len->width &&
      separate->height != output_len->height) {
    bit = ff_set_dimensions(output_len, separate->width, separate->height);
    if (bit < 0)
      return bit;
  }
  if ((bit = ff_get_buffer(output_len, rotated_image, 0)) < 0)
    return bit;
  memset(rotated_image->rc[0], 0,
         separate->height * rotated_image->linesize[0]);
  rotated_image->pict_type = AV_PICTURE_TYPE_I;
  rotated_image->palette_has_changed = 1;
  src_size = bytestream2_tell(&separate->g) + table_id;
  i = (uint32_t *)rotated_image->rc[1];
  if (sbuf == 1 && table_id > 1 && bytestream2_peek_byte(&separate->g) < 6) {
    int regs = bytestream2_get_byte(&separate->g);
    ymax = 4;
    for (s_len = 0; s_len < ymax; s_len++)
      i[s_len] = green_primary[num[regs][s_len]];
  } else if (sbuf == 2) {
    ymax = FFMIN(table_id, 16);
    for (s_len = 0; s_len < ymax; s_len++) {
      int blue = bytestream2_get_byte(&separate->g);
      i[s_len] = green_primary[FFMIN(blue, 15)];
    }
  } else if (sbuf == 3) {
    ymax = FFMIN(table_id, 16);
    for (s_len = 0; s_len < ymax; s_len++) {
      int blue = bytestream2_get_byte(&separate->g);
      i[s_len] = iov_len[FFMIN(blue, 63)];
    }
  } else if (sbuf == 4 || sbuf == 5) {
    ymax = FFMIN(table_id / 3, 256);
    for (s_len = 0; s_len < ymax; s_len++) {
      i[s_len] = bytestream2_get_be24(&separate->g) << 2;
      i[s_len] |= 0xFFU << 24 | i[s_len] >> 6 & 0x30303;
    }
  } else {
    if (addr == 1) {
      ymax = 2;
      i[0] = 0xFF000000;
      i[1] = 0xFFFFFFFF;
    } else if (addr == 2) {
      ymax = 4;
      for (s_len = 0; s_len < ymax; s_len++)
        i[s_len] = green_primary[num[0][s_len]];
    } else {
      ymax = 16;
      memcpy(i, green_primary, ymax * 4);
    }
  } // fill remaining palette entries memset ( i + ymax , 0 , AVPALETTE_SIZE -
    // ymax * 4 ) ; // skip remaining palette bytes bytestream2_seek ( &
    // separate -> g , src_size , SEEK_SET ) ; success = 0 ; env = separate ->
    // height - 1 ; if ( bytestream2_get_le16 ( & separate -> g ) ) {  = 0 ;
    // target = 0 ; while ( bytestream2_get_bytes_left ( & separate -> g ) >= 6
    // ) { int size , rows , endp , np ; endp = bytestream2_get_bytes_left ( &
    // separate -> g ) ; np = bytestream2_get_le16 ( & separate -> g ) ; size =
    // endp - FFMIN ( endp , np ) ; // ignore uncompressed block size
    // bytestream2_skip ( & separate -> g , 2 ) ; rows = bytestream2_get_byte (
    // & separate -> g ) ; while ( target < separate -> nb_planes &&
    // bytestream2_get_bytes_left ( & separate -> g ) > size ) { int p_image = 1
    // ; success = bytestream2_get_byte ( & separate -> g ) ; if ( success ==
    // rows ) { p_image = bytestream2_get_byte ( & separate -> g ) ; if (
    // p_image == 0 ) p_image = bytestream2_get_le16 ( & separate -> g ) ;
    // success = bytestream2_get_byte ( & separate -> g ) ; } if ( !
    // bytestream2_get_bytes_left ( & separate -> g ) ) break ; if ( compno == 8
    // ) { picmemset_8bpp ( separate , rotated_image , success , p_image , &  ,
    // & env ) ; if ( env < 0 ) goto finish ; } else { picmemset ( separate ,
    // rotated_image , success , p_image , &  , & env , & target , compno ) ; }
    // } } if (  < output_len -> width ) { int p_image = ( env + 1 ) *
    // output_len -> width -  ; if ( compno == 8 ) picmemset_8bpp ( separate ,
    // rotated_image , success , p_image , &  , & env ) ; else picmemset (
    // separate , rotated_image , success , p_image / ( 8 / compno ) , &  , &
    // env , & target , compno ) ; } } else { while ( env >= 0 &&
    // bytestream2_get_bytes_left ( & separate -> g ) > 0 ) { memcpy (
    // rotated_image -> rc [ 0 ] + env * rotated_image -> linesize [ 0 ] ,
    // separate -> g . buffer , FFMIN ( output_len -> width ,
    // bytestream2_get_bytes_left ( & separate -> g ) ) ) ; bytestream2_skip ( &
    // separate -> g , output_len -> width ) ; env -- ; } } finish : * x1 = 1 ;
    // return ci -> size ; }