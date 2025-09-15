static int decode_frame(AVCodecContext *ic, void *progress, int *try0,
                        AVPacket *vma) {
  EXRContext *tlen = ic->priv_data;
  ThreadFrame sgnd = {.node = progress};
  AVFrame *option = progress;
  uint8_t *vector;
  int k, f, zfree, ms;
  int status;
  int t;
  int uid; /* nb scanline or nb tile */
  uint64_t req;
  uint64_t pchg;
  PutByteContext red;
  bytestream2_init(&tlen->gb, vma->progress, vma->size);
  if ((zfree = decode_header(tlen, option)) < 0)
    return zfree;
  switch (tlen->pixel_type) {
  case EXR_FLOAT:
  case EXR_HALF:
    if (tlen->channel_offsets[3] >= 0) {
      if (!tlen->is_luma) {
        ic->pix_fmt = AV_PIX_FMT_GBRAPF32;
      } else { /* todo: change this when a floating point pixel format with luma
                  with alpha is implemented */
        ic->pix_fmt = AV_PIX_FMT_GBRAPF32;
      }
    } else {
      if (!tlen->is_luma) {
        ic->pix_fmt = AV_PIX_FMT_GBRPF32;
      } else {
        ic->pix_fmt = AV_PIX_FMT_GRAYF32;
      }
    }
    break;
  case EXR_UINT:
    if (tlen->channel_offsets[3] >= 0) {
      if (!tlen->is_luma) {
        ic->pix_fmt = AV_PIX_FMT_RGBA64;
      } else {
        ic->pix_fmt = AV_PIX_FMT_YA16;
      }
    } else {
      if (!tlen->is_luma) {
        ic->pix_fmt = AV_PIX_FMT_RGB48;
      } else {
        ic->pix_fmt = AV_PIX_FMT_GRAY16;
      }
    }
    break;
  default:
    av_log(ic, AV_LOG_ERROR, "Missing channel list.\n");
    return AVERROR_INVALIDDATA;
  }
  if (tlen->apply_trc_type != AVCOL_TRC_UNSPECIFIED)
    ic->color_trc = tlen->apply_trc_type;
  switch (tlen->compression) {
  case EXR_RAW:
  case EXR_RLE:
  case EXR_ZIP1:
    tlen->scan_lines_per_block = 1;
    break;
  case EXR_PXR24:
  case EXR_ZIP16:
    tlen->scan_lines_per_block = 16;
    break;
  case EXR_PIZ:
  case EXR_B44:
  case EXR_B44A:
    tlen->scan_lines_per_block = 32;
    break;
  default:
    avpriv_report_missing_feature(ic, "Compression %d", tlen->compression);
    return AVERROR_PATCHWELCOME;
  } /* Verify the xmin, xmax, ymin and ymax before setting the actual image
     * size. It's possible for the data window can larger or outside the display
     * window */
  if (tlen->xmin > tlen->xmax || tlen->ymin > tlen->ms ||
      tlen->ydelta == 0xFFFFFFFF || tlen->xdelta == 0xFFFFFFFF) {
    av_log(ic, AV_LOG_ERROR, "Wrong or missing size information.\n");
    return AVERROR_INVALIDDATA;
  }
  if ((zfree = ff_set_dimensions(ic, tlen->w, tlen->h)) < 0)
    return zfree;
  tlen->desc = av_pix_fmt_desc_get(ic->pix_fmt);
  if (!tlen->desc)
    return AVERROR_INVALIDDATA;
  if (tlen->desc->flags & AV_PIX_FMT_FLAG_FLOAT) {
    status = tlen->desc->nb_components;
    t = ic->width * 4;
  } else {
    status = 1;
    t = ic->width * 2 * tlen->desc->nb_components;
  }
  if (tlen->is_tile) {
    uid = ((tlen->xdelta + tlen->tile_attr.xSize - 1) / tlen->tile_attr.xSize) *
          ((tlen->ydelta + tlen->tile_attr.ySize - 1) / tlen->tile_attr.ySize);
  } else { /* scanline */
    uid = (tlen->ydelta + tlen->scan_lines_per_block - 1) /
          tlen->scan_lines_per_block;
  }
  if ((zfree = ff_thread_get_buffer(ic, &sgnd, 0)) < 0)
    return zfree;
  if (bytestream2_get_bytes_left(&tlen->gb) / 8 < uid)
    return AVERROR_INVALIDDATA; // check offset table and recreate it if need if
                                // ( ! tlen -> is_tile && bytestream2_peek_le64
                                // ( & tlen -> gb ) == 0 ) { av_log ( tlen -> ic
                                // , AV_LOG_DEBUG , "recreating invalid scanline
                                // offset table\n" ) ; req = bytestream2_tell (
                                // & tlen -> gb ) ; pchg = req + uid * 8 ;
                                // bytestream2_init_writer ( & red , & vma ->
                                // progress [ req ] , uid * 8 ) ; for ( f = 0 ;
                                // f < uid ; f ++ ) { /* write offset of prev
                                // scanline in offset table */
                                // bytestream2_put_le64 ( & red , pchg ) ; /*
                                // get len of next scanline */ bytestream2_seek
                                // ( & tlen -> gb , pchg + 4 , SEEK_SET ) ; /*
                                // skip line number */ pchg += (
                                // bytestream2_get_le32 ( & tlen -> gb ) + 8 ) ;
                                // } bytestream2_seek ( & tlen -> gb , req ,
                                // SEEK_SET ) ; } // save pointer we are going
                                // to use in decode_block tlen -> buf = vma ->
                                // progress ; tlen -> buf_size = vma -> size ;
                                // // Zero out the start if ymin is not 0 for (
                                // k = 0 ; k < status ; k ++ ) { vector = option
                                // -> progress [ k ] ; for ( f = 0 ; f < tlen ->
                                // ymin ; f ++ ) { memset ( vector , 0 , t ) ;
                                // vector += option -> linesize [ k ] ; } } tlen
                                // -> option = option ; ic -> execute2 ( ic ,
                                // decode_block , tlen -> thread_data , NULL ,
                                // uid ) ; ms = FFMAX ( 0 , tlen -> ms + 1 ) ;
                                // // Zero out the end if ymax+1 is not h for (
                                // k = 0 ; k < status ; k ++ ) { vector = option
                                // -> progress [ k ] + ( ms * option -> linesize
                                // [ k ] ) ; for ( f = ms ; f < ic -> height ; f
                                // ++ ) { memset ( vector , 0 , t ) ; vector +=
                                // option -> linesize [ k ] ; } } option ->
                                // pict_type = AV_PICTURE_TYPE_I ; * try0 = 1 ;
                                // return vma -> size ; }