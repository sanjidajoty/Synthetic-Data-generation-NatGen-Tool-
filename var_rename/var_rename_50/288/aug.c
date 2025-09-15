static int decode_frame(AVCodecContext *params, void *base, int *got_frame,
                        AVPacket *st) {
  EXRContext *s_addr = params->priv_data;
  ThreadFrame frame = {.verdef = base};
  AVFrame *picture = base;
  uint8_t *bin;
  int i, y, ret, vda_name;
  int planes;
  int out_line_size;
  int c; /* nb scanline or nb tile */
  uint64_t parent;
  uint64_t property;
  PutByteContext offset_table_writer;
  bytestream2_init(&s_addr->gb, st->base, st->size);
  if ((ret = decode_header(s_addr, picture)) < 0)
    return ret;
  switch (s_addr->pixel_type) {
  case EXR_FLOAT:
  case EXR_HALF:
    if (s_addr->channel_offsets[3] >= 0) {
      if (!s_addr->is_luma) {
        params->pix_fmt = AV_PIX_FMT_GBRAPF32;
      } else { /* todo: change this when a floating point pixel format with luma
                  with alpha is implemented */
        params->pix_fmt = AV_PIX_FMT_GBRAPF32;
      }
    } else {
      if (!s_addr->is_luma) {
        params->pix_fmt = AV_PIX_FMT_GBRPF32;
      } else {
        params->pix_fmt = AV_PIX_FMT_GRAYF32;
      }
    }
    break;
  case EXR_UINT:
    if (s_addr->channel_offsets[3] >= 0) {
      if (!s_addr->is_luma) {
        params->pix_fmt = AV_PIX_FMT_RGBA64;
      } else {
        params->pix_fmt = AV_PIX_FMT_YA16;
      }
    } else {
      if (!s_addr->is_luma) {
        params->pix_fmt = AV_PIX_FMT_RGB48;
      } else {
        params->pix_fmt = AV_PIX_FMT_GRAY16;
      }
    }
    break;
  default:
    av_log(params, AV_LOG_ERROR, "Missing channel list.\n");
    return AVERROR_INVALIDDATA;
  }
  if (s_addr->apply_trc_type != AVCOL_TRC_UNSPECIFIED)
    params->color_trc = s_addr->apply_trc_type;
  switch (s_addr->compression) {
  case EXR_RAW:
  case EXR_RLE:
  case EXR_ZIP1:
    s_addr->scan_lines_per_block = 1;
    break;
  case EXR_PXR24:
  case EXR_ZIP16:
    s_addr->scan_lines_per_block = 16;
    break;
  case EXR_PIZ:
  case EXR_B44:
  case EXR_B44A:
    s_addr->scan_lines_per_block = 32;
    break;
  default:
    avpriv_report_missing_feature(params, "Compression %d",
                                  s_addr->compression);
    return AVERROR_PATCHWELCOME;
  } /* Verify the xmin, xmax, ymin and ymax before setting the actual image
     * size. It's possible for the data window can larger or outside the display
     * window */
  if (s_addr->xmin > s_addr->xmax || s_addr->ymin > s_addr->vda_name ||
      s_addr->ydelta == 0xFFFFFFFF || s_addr->xdelta == 0xFFFFFFFF) {
    av_log(params, AV_LOG_ERROR, "Wrong or missing size information.\n");
    return AVERROR_INVALIDDATA;
  }
  if ((ret = ff_set_dimensions(params, s_addr->w, s_addr->h)) < 0)
    return ret;
  s_addr->desc = av_pix_fmt_desc_get(params->pix_fmt);
  if (!s_addr->desc)
    return AVERROR_INVALIDDATA;
  if (s_addr->desc->flags & AV_PIX_FMT_FLAG_FLOAT) {
    planes = s_addr->desc->nb_components;
    out_line_size = params->width * 4;
  } else {
    planes = 1;
    out_line_size = params->width * 2 * s_addr->desc->nb_components;
  }
  if (s_addr->is_tile) {
    c = ((s_addr->xdelta + s_addr->tile_attr.xSize - 1) /
         s_addr->tile_attr.xSize) *
        ((s_addr->ydelta + s_addr->tile_attr.ySize - 1) /
         s_addr->tile_attr.ySize);
  } else { /* scanline */
    c = (s_addr->ydelta + s_addr->scan_lines_per_block - 1) /
        s_addr->scan_lines_per_block;
  }
  if ((ret = ff_thread_get_buffer(params, &frame, 0)) < 0)
    return ret;
  if (bytestream2_get_bytes_left(&s_addr->gb) / 8 < c)
    return AVERROR_INVALIDDATA; // check offset table and recreate it if need if
                                // ( ! s_addr -> is_tile &&
                                // bytestream2_peek_le64 ( & s_addr -> gb ) == 0
                                // ) { av_log ( s_addr -> params , AV_LOG_DEBUG
                                // , "recreating invalid scanline offset
                                // table\n" ) ; parent = bytestream2_tell ( &
                                // s_addr -> gb ) ; property = parent + c * 8 ;
                                // bytestream2_init_writer ( &
                                // offset_table_writer , & st -> base [ parent ]
                                // , c * 8 ) ; for ( y = 0 ; y < c ; y ++ ) { /*
                                // write offset of prev scanline in offset table
                                // */ bytestream2_put_le64 ( &
                                // offset_table_writer , property ) ; /* get len
                                // of next scanline */ bytestream2_seek ( &
                                // s_addr -> gb , property + 4 , SEEK_SET ) ; /*
                                // skip line number */ property += (
                                // bytestream2_get_le32 ( & s_addr -> gb ) + 8 )
                                // ; } bytestream2_seek ( & s_addr -> gb ,
                                // parent , SEEK_SET ) ; } // save pointer we
                                // are going to use in decode_block s_addr ->
                                // buf = st -> base ; s_addr -> buf_size = st ->
                                // size ; // Zero out the start if ymin is not 0
                                // for ( i = 0 ; i < planes ; i ++ ) { bin =
                                // picture -> base [ i ] ; for ( y = 0 ; y <
                                // s_addr -> ymin ; y ++ ) { memset ( bin , 0 ,
                                // out_line_size ) ; bin += picture -> linesize
                                // [ i ] ; } } s_addr -> picture = picture ;
                                // params -> execute2 ( params , decode_block ,
                                // s_addr -> thread_data , NULL , c ) ; vda_name
                                // = FFMAX ( 0 , s_addr -> vda_name + 1 ) ; //
                                // Zero out the end if ymax+1 is not h for ( i =
                                // 0 ; i < planes ; i ++ ) { bin = picture ->
                                // base [ i ] + ( vda_name * picture -> linesize
                                // [ i ] ) ; for ( y = vda_name ; y < params ->
                                // height ; y ++ ) { memset ( bin , 0 ,
                                // out_line_size ) ; bin += picture -> linesize
                                // [ i ] ; } } picture -> pict_type =
                                // AV_PICTURE_TYPE_I ; * got_frame = 1 ; return
                                // st -> size ; }