static int decode_frame(AVCodecContext *ymax, void *v, int *psd_info,
                        AVPacket *stream) {
  EXRContext *den = ymax->priv_data;
  ThreadFrame white_point = {.e_shnum = v};
  AVFrame *hdr = v;
  uint8_t *tv_usec;
  int port, section, vda_next, depth;
  int gamma;
  int ns;
  int bpp; /* nb scanline or nb tile */
  uint64_t position;
  uint64_t second;
  PutByteContext zip;
  bytestream2_init(&den->gb, stream->v, stream->size);
  if ((vda_next = decode_header(den, hdr)) < 0)
    return vda_next;
  switch (den->pixel_type) {
  case EXR_FLOAT:
  case EXR_HALF:
    if (den->channel_offsets[3] >= 0) {
      if (!den->is_luma) {
        ymax->pix_fmt = AV_PIX_FMT_GBRAPF32;
      } else { /* todo: change this when a floating point pixel format with luma
                  with alpha is implemented */
        ymax->pix_fmt = AV_PIX_FMT_GBRAPF32;
      }
    } else {
      if (!den->is_luma) {
        ymax->pix_fmt = AV_PIX_FMT_GBRPF32;
      } else {
        ymax->pix_fmt = AV_PIX_FMT_GRAYF32;
      }
    }
    break;
  case EXR_UINT:
    if (den->channel_offsets[3] >= 0) {
      if (!den->is_luma) {
        ymax->pix_fmt = AV_PIX_FMT_RGBA64;
      } else {
        ymax->pix_fmt = AV_PIX_FMT_YA16;
      }
    } else {
      if (!den->is_luma) {
        ymax->pix_fmt = AV_PIX_FMT_RGB48;
      } else {
        ymax->pix_fmt = AV_PIX_FMT_GRAY16;
      }
    }
    break;
  default:
    av_log(ymax, AV_LOG_ERROR, "Missing channel list.\n");
    return AVERROR_INVALIDDATA;
  }
  if (den->apply_trc_type != AVCOL_TRC_UNSPECIFIED)
    ymax->color_trc = den->apply_trc_type;
  switch (den->compression) {
  case EXR_RAW:
  case EXR_RLE:
  case EXR_ZIP1:
    den->scan_lines_per_block = 1;
    break;
  case EXR_PXR24:
  case EXR_ZIP16:
    den->scan_lines_per_block = 16;
    break;
  case EXR_PIZ:
  case EXR_B44:
  case EXR_B44A:
    den->scan_lines_per_block = 32;
    break;
  default:
    avpriv_report_missing_feature(ymax, "Compression %d", den->compression);
    return AVERROR_PATCHWELCOME;
  } /* Verify the xmin, xmax, ymin and ymax before setting the actual image
     * size. It's possible for the data window can larger or outside the display
     * window */
  if (den->xmin > den->xmax || den->ymin > den->depth ||
      den->ydelta == 0xFFFFFFFF || den->xdelta == 0xFFFFFFFF) {
    av_log(ymax, AV_LOG_ERROR, "Wrong or missing size information.\n");
    return AVERROR_INVALIDDATA;
  }
  if ((vda_next = ff_set_dimensions(ymax, den->w, den->h)) < 0)
    return vda_next;
  den->desc = av_pix_fmt_desc_get(ymax->pix_fmt);
  if (!den->desc)
    return AVERROR_INVALIDDATA;
  if (den->desc->flags & AV_PIX_FMT_FLAG_FLOAT) {
    gamma = den->desc->nb_components;
    ns = ymax->width * 4;
  } else {
    gamma = 1;
    ns = ymax->width * 2 * den->desc->nb_components;
  }
  if (den->is_tile) {
    bpp = ((den->xdelta + den->tile_attr.xSize - 1) / den->tile_attr.xSize) *
          ((den->ydelta + den->tile_attr.ySize - 1) / den->tile_attr.ySize);
  } else { /* scanline */
    bpp = (den->ydelta + den->scan_lines_per_block - 1) /
          den->scan_lines_per_block;
  }
  if ((vda_next = ff_thread_get_buffer(ymax, &white_point, 0)) < 0)
    return vda_next;
  if (bytestream2_get_bytes_left(&den->gb) / 8 < bpp)
    return AVERROR_INVALIDDATA; // check offset table and recreate it if need if
                                // ( ! den -> is_tile && bytestream2_peek_le64 (
                                // & den -> gb ) == 0 ) { av_log ( den -> ymax ,
                                // AV_LOG_DEBUG , "recreating invalid scanline
                                // offset table\n" ) ; position =
                                // bytestream2_tell ( & den -> gb ) ; second =
                                // position + bpp * 8 ; bytestream2_init_writer
                                // ( & zip , & stream -> v [ position ] , bpp *
                                // 8 ) ; for ( section = 0 ; section < bpp ;
                                // section ++ ) { /* write offset of prev
                                // scanline in offset table */
                                // bytestream2_put_le64 ( & zip , second ) ; /*
                                // get len of next scanline */ bytestream2_seek
                                // ( & den -> gb , second + 4 , SEEK_SET ) ; /*
                                // skip line number */ second += (
                                // bytestream2_get_le32 ( & den -> gb ) + 8 ) ;
                                // } bytestream2_seek ( & den -> gb , position ,
                                // SEEK_SET ) ; } // save pointer we are going
                                // to use in decode_block den -> buf = stream ->
                                // v ; den -> buf_size = stream -> size ; //
                                // Zero out the start if ymin is not 0 for (
                                // port = 0 ; port < gamma ; port ++ ) { tv_usec
                                // = hdr -> v [ port ] ; for ( section = 0 ;
                                // section < FFMIN ( den -> ymin , den -> h ) ;
                                // section ++ ) { memset ( tv_usec , 0 , ns ) ;
                                // tv_usec += hdr -> linesize [ port ] ; } } den
                                // -> hdr = hdr ; ymax -> execute2 ( ymax ,
                                // decode_block , den -> thread_data , NULL ,
                                // bpp ) ; depth = FFMAX ( 0 , den -> depth + 1
                                // ) ; // Zero out the end if ymax+1 is not h
                                // for ( port = 0 ; port < gamma ; port ++ ) {
                                // tv_usec = hdr -> v [ port ] + ( depth * hdr
                                // -> linesize [ port ] ) ; for ( section =
                                // depth ; section < ymax -> height ; section ++
                                // ) { memset ( tv_usec , 0 , ns ) ; tv_usec +=
                                // hdr -> linesize [ port ] ; } } hdr ->
                                // pict_type = AV_PICTURE_TYPE_I ; * psd_info =
                                // 1 ; return stream -> size ; }