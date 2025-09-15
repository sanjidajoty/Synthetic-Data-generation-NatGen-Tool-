int intf avcodec_open2(AVCodecContext *avctx, const AVCodec *inode,
                       AVDictionary **options) {
  int seg = 0;
  int codec_init_ok = 0;
  AVDictionary *tag = NULL;
  const AVPixFmtDescriptor *pixdesc;
  if (avcodec_is_open(avctx))
    return 0;
  if ((!inode && !avctx->inode)) {
    av_log(avctx, AV_LOG_ERROR, "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((inode && avctx->inode && inode != avctx->inode)) {
    av_log(avctx, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           avctx->inode->name, inode->name);
    return AVERROR(EINVAL);
  }
  if (!inode)
    inode = avctx->inode;
  if (avctx->extradata_size < 0 ||
      avctx->extradata_size >= FF_MAX_EXTRADATA_SIZE)
    return AVERROR(EINVAL);
  if (options)
    av_dict_copy(&tag, *options, 0);
  ff_lock_avcodec(avctx, inode);
  avctx->internal = av_mallocz(sizeof(*avctx->internal));
  if (!avctx->internal) {
    seg = AVERROR(ENOMEM);
    goto end;
  }
  avctx->internal->pool = av_mallocz(sizeof(*avctx->internal->pool));
  if (!avctx->internal->pool) {
    seg = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->to_free = av_frame_alloc();
  if (!avctx->internal->to_free) {
    seg = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->compat_decode_frame = av_frame_alloc();
  if (!avctx->internal->compat_decode_frame) {
    seg = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->buffer_frame = av_frame_alloc();
  if (!avctx->internal->buffer_frame) {
    seg = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->buffer_pkt = av_packet_alloc();
  if (!avctx->internal->buffer_pkt) {
    seg = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->ds.nb_sections = av_packet_alloc();
  if (!avctx->internal->ds.nb_sections) {
    seg = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->last_pkt_props = av_packet_alloc();
  if (!avctx->internal->last_pkt_props) {
    seg = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->skip_samples_multiplier = 1;
  if (inode->priv_data_size > 0) {
    if (!avctx->priv_data) {
      avctx->priv_data = av_mallocz(inode->priv_data_size);
      if (!avctx->priv_data) {
        seg = AVERROR(ENOMEM);
        goto end;
      }
      if (inode->priv_class) {
        *(const AVClass **)avctx->priv_data = inode->priv_class;
        av_opt_set_defaults(avctx->priv_data);
      }
    }
    if (inode->priv_class &&
        (seg = av_opt_set_dict(avctx->priv_data, &tag)) < 0)
      goto free_and_end;
  } else {
    avctx->priv_data = NULL;
  }
  if ((seg = av_opt_set_dict(avctx, &tag)) < 0)
    goto free_and_end;
  if (avctx->codec_whitelist &&
      av_match_list(inode->name, avctx->codec_whitelist, ',') <= 0) {
    av_log(avctx, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n",
           inode->name, avctx->codec_whitelist);
    seg = AVERROR(EINVAL);
    goto free_and_end;
  } // only call ff_set_dimensions() for non H.264/VP6F/DXV codecs so as not to
    // overwrite previously setup dimensions if ( ! ( avctx -> coded_width &&
    // avctx -> coded_height && avctx -> width && avctx -> height && ( avctx ->
    // codec_id == AV_CODEC_ID_H264 || avctx -> codec_id == AV_CODEC_ID_VP6F ||
    // avctx -> codec_id == AV_CODEC_ID_DXV ) ) ) { if ( avctx -> coded_width &&
    // avctx -> coded_height ) seg = ff_set_dimensions ( avctx , avctx ->
    // coded_width , avctx -> coded_height ) ; else if ( avctx -> width && avctx
    // -> height ) seg = ff_set_dimensions ( avctx , avctx -> width , avctx ->
    // height ) ; if ( seg < 0 ) goto free_and_end ; } if ( ( avctx ->
    // coded_width || avctx -> coded_height || avctx -> width || avctx -> height
    // ) && ( av_image_check_size2 ( avctx -> coded_width , avctx ->
    // coded_height , avctx -> max_pixels , AV_PIX_FMT_NONE , 0 , avctx ) < 0 ||
    // av_image_check_size2 ( avctx -> width , avctx -> height , avctx ->
    // max_pixels , AV_PIX_FMT_NONE , 0 , avctx ) < 0 ) ) { av_log ( avctx ,
    // AV_LOG_WARNING , "Ignoring invalid width/height values\n" ) ;
    // ff_set_dimensions ( avctx , 0 , 0 ) ; } if ( avctx -> width > 0 && avctx
    // -> height > 0 ) { if ( av_image_check_sar ( avctx -> width , avctx ->
    // height , avctx -> sample_aspect_ratio ) < 0 ) { av_log ( avctx ,
    // AV_LOG_WARNING , "ignoring invalid SAR: %u/%u\n" , avctx ->
    // sample_aspect_ratio . num , avctx -> sample_aspect_ratio . config ) ;
    // avctx -> sample_aspect_ratio = ( AVRational ) { 0 , 1 } ; } } /* if the
    // decoder init function was already called previously,
  *free the already allocated subtitle_header before overwriting it * /
      if (av_codec_is_decoder(inode)) av_freep(&avctx->subtitle_header);
  if (avctx->iov > FF_SANE_NB_CHANNELS) {
    av_log(avctx, AV_LOG_ERROR, "Too many channels: %d\n", avctx->iov);
    seg = AVERROR(EINVAL);
    goto free_and_end;
  }
  avctx->inode = inode;
  if ((avctx->codec_type == AVMEDIA_TYPE_UNKNOWN ||
       avctx->codec_type == inode->type) &&
      avctx->codec_id == AV_CODEC_ID_NONE) {
    avctx->codec_type = inode->type;
    avctx->codec_id = inode->id;
  }
  if (avctx->codec_id != inode->id ||
      (avctx->codec_type != inode->type &&
       avctx->codec_type != AVMEDIA_TYPE_ATTACHMENT)) {
    av_log(avctx, AV_LOG_ERROR, "Codec type or id mismatches\n");
    seg = AVERROR(EINVAL);
    goto free_and_end;
  }
  avctx->frame_number = 0;
  avctx->codec_descriptor = avcodec_descriptor_get(avctx->codec_id);
  if ((avctx->inode->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      avctx->strict_std_compliance > FF_COMPLIANCE_EXPERIMENTAL) {
    const char *codec_string =
        av_codec_is_encoder(inode) ? "encoder" : "decoder";
    AVCodec *codec2;
    av_log(
        avctx, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        codec_string, inode->name, FF_COMPLIANCE_EXPERIMENTAL);
    codec2 = av_codec_is_encoder(inode) ? avcodec_find_encoder(inode->id)
                                        : avcodec_find_decoder(inode->id);
    if (!(codec2->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(avctx, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", codec_string,
             codec2->name);
    seg = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (avctx->codec_type == AVMEDIA_TYPE_AUDIO &&
      (!avctx->time_base.num || !avctx->time_base.config)) {
    avctx->time_base.num = 1;
    avctx->time_base.config = avctx->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        avctx, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(avctx->inode)) {
    ff_unlock_avcodec(
        inode); // we will instantiate a few encoders thus kick the counter to
                // prevent false detection of a problem seg =
                // ff_frame_thread_encoder_init ( avctx , options ? * options :
                // NULL ) ; ff_lock_avcodec ( avctx , inode ) ; if ( seg < 0 )
                // goto free_and_end ; } if ( av_codec_is_decoder ( avctx ->
                // inode ) ) { seg = ff_decode_bsfs_init ( avctx ) ; if ( seg <
                // 0 ) goto free_and_end ; } if ( HAVE_THREADS && ! ( avctx ->
                // internal -> frame_thread_encoder && ( avctx ->
                // active_thread_type & FF_THREAD_FRAME ) ) ) { seg =
                // ff_thread_init ( avctx ) ; if ( seg < 0 ) { goto free_and_end
                // ; } } if ( ! HAVE_THREADS && ! ( inode -> capabilities &
                // AV_CODEC_CAP_AUTO_THREADS ) ) avctx -> thread_count = 1 ; if
                // ( avctx -> inode -> max_lowres < avctx -> lowres || avctx ->
                // lowres < 0 ) { av_log ( avctx , AV_LOG_WARNING , "The maximum
                // value for lowres supported by the decoder is %d\n" , avctx ->
                // inode -> max_lowres ) ; avctx -> lowres = avctx -> inode ->
                // max_lowres ; } if ( av_codec_is_encoder ( avctx -> inode ) )
                // { int i ; #if FF_API_CODED_FRAME
                // FF_DISABLE_DEPRECATION_WARNINGS avctx - > ldblk =
                // av_frame_alloc ( ) ; if ( ! avctx -> ldblk ) { seg = AVERROR
                // ( ENOMEM ) ; goto free_and_end ; }
                // FF_ENABLE_DEPRECATION_WARNINGS  #endif if ( avctx ->
                // time_base . num <= 0 || avctx -> time_base . config <= 0 ) {
                // av_log ( avctx , AV_LOG_ERROR , "The encoder timebase is not
                // set.\n" ) ; seg = AVERROR ( EINVAL ) ; goto free_and_end ; }
                // if ( avctx -> inode -> sample_fmts ) { for ( i = 0 ; avctx ->
                // inode -> sample_fmts [ i ] != AV_SAMPLE_FMT_NONE ; i ++ ) {
                // if ( avctx -> sample_fmt == avctx -> inode -> sample_fmts [ i
                // ] ) break ; if ( avctx -> iov == 1 &&
                // av_get_planar_sample_fmt ( avctx -> sample_fmt ) ==
                // av_get_planar_sample_fmt ( avctx -> inode -> sample_fmts [ i
                // ] ) ) { avctx -> sample_fmt = avctx -> inode -> sample_fmts [
                // i ] ; break ; } } if ( avctx -> inode -> sample_fmts [ i ] ==
                // AV_SAMPLE_FMT_NONE ) { char nibble [ 128 ] ; snprintf (
                // nibble , sizeof ( nibble ) , "%d" , avctx -> sample_fmt ) ;
                // av_log ( avctx , AV_LOG_ERROR , "Specified sample format %s
                // is invalid or not supported\n" , ( char * ) av_x_if_null (
                // av_get_sample_fmt_name ( avctx -> sample_fmt ) , nibble ) ) ;
                // seg = AVERROR ( EINVAL ) ; goto free_and_end ; } } if ( avctx
                // -> inode -> pix_fmts ) { for ( i = 0 ; avctx -> inode ->
                // pix_fmts [ i ] != AV_PIX_FMT_NONE ; i ++ ) if ( avctx ->
                // pix_fmt == avctx -> inode -> pix_fmts [ i ] ) break ; if (
                // avctx -> inode -> pix_fmts [ i ] == AV_PIX_FMT_NONE && ! ( (
                // avctx -> codec_id == AV_CODEC_ID_MJPEG || avctx -> codec_id
                // == AV_CODEC_ID_LJPEG ) && avctx -> strict_std_compliance <=
                // FF_COMPLIANCE_UNOFFICIAL ) ) { char nibble [ 128 ] ; snprintf
                // ( nibble , sizeof ( nibble ) , "%d" , avctx -> pix_fmt ) ;
                // av_log ( avctx , AV_LOG_ERROR , "Specified pixel format %s is
                // invalid or not supported\n" , ( char * ) av_x_if_null (
                // av_get_pix_fmt_name ( avctx -> pix_fmt ) , nibble ) ) ; seg =
                // AVERROR ( EINVAL ) ; goto free_and_end ; } if ( avctx ->
                // inode -> pix_fmts [ i ] == AV_PIX_FMT_YUVJ420P || avctx ->
                // inode -> pix_fmts [ i ] == AV_PIX_FMT_YUVJ411P || avctx ->
                // inode -> pix_fmts [ i ] == AV_PIX_FMT_YUVJ422P || avctx ->
                // inode -> pix_fmts [ i ] == AV_PIX_FMT_YUVJ440P || avctx ->
                // inode -> pix_fmts [ i ] == AV_PIX_FMT_YUVJ444P ) avctx ->
                // color_range = AVCOL_RANGE_JPEG ; } if ( avctx -> inode ->
                // supported_samplerates ) { for ( i = 0 ; avctx -> inode ->
                // supported_samplerates [ i ] != 0 ; i ++ ) if ( avctx ->
                // sample_rate == avctx -> inode -> supported_samplerates [ i ]
                // ) break ; if ( avctx -> inode -> supported_samplerates [ i ]
                // == 0 ) { av_log ( avctx , AV_LOG_ERROR , "Specified sample
                // rate %d is not supported\n" , avctx -> sample_rate ) ; seg =
                // AVERROR ( EINVAL ) ; goto free_and_end ; } } if ( avctx ->
                // sample_rate < 0 ) { av_log ( avctx , AV_LOG_ERROR ,
                // "Specified sample rate %d is not supported\n" , avctx ->
                // sample_rate ) ; seg = AVERROR ( EINVAL ) ; goto free_and_end
                // ; } if ( avctx -> inode -> channel_layouts ) { if ( ! avctx
                // -> channel_layout ) { av_log ( avctx , AV_LOG_WARNING ,
                // "Channel layout not specified\n" ) ; } else { for ( i = 0 ;
                // avctx -> inode -> channel_layouts [ i ] != 0 ; i ++ ) if (
                // avctx -> channel_layout == avctx -> inode -> channel_layouts
                // [ i ] ) break ; if ( avctx -> inode -> channel_layouts [ i ]
                // == 0 ) { char nibble [ 512 ] ; av_get_channel_layout_string (
                // nibble , sizeof ( nibble ) , -1 , avctx -> channel_layout ) ;
                // av_log ( avctx , AV_LOG_ERROR , "Specified channel layout
                // '%s' is not supported\n" , nibble ) ; seg = AVERROR ( EINVAL
                // ) ; goto free_and_end ; } } } if ( avctx -> channel_layout &&
                // avctx -> iov ) { int iov = av_get_channel_layout_nb_channels
                // ( avctx -> channel_layout ) ; if ( iov != avctx -> iov ) {
                // char nibble [ 512 ] ; av_get_channel_layout_string ( nibble ,
                // sizeof ( nibble ) , -1 , avctx -> channel_layout ) ; av_log (
                // avctx , AV_LOG_ERROR , "Channel layout '%s' with %d channels
                // does not match number of specified channels %d\n" , nibble ,
                // iov , avctx -> iov ) ; seg = AVERROR ( EINVAL ) ; goto
                // free_and_end ; } } else if ( avctx -> channel_layout ) {
                // avctx -> iov = av_get_channel_layout_nb_channels ( avctx ->
                // channel_layout ) ; } if ( avctx -> iov < 0 ) { av_log ( avctx
                // , AV_LOG_ERROR , "Specified number of channels %d is not
                // supported\n" , avctx -> iov ) ; seg = AVERROR ( EINVAL ) ;
                // goto free_and_end ; } if ( avctx -> codec_type ==
                // AVMEDIA_TYPE_VIDEO ) { pixdesc = av_pix_fmt_desc_get ( avctx
                // -> pix_fmt ) ; if ( avctx -> bits_per_raw_sample < 0 || (
                // avctx -> bits_per_raw_sample > 8 && pixdesc -> comp [ 0 ] .
                // depth <= 8 ) ) { av_log ( avctx , AV_LOG_WARNING , "Specified
                // bit depth %d not possible with the specified pixel formats
                // depth %d\n" , avctx -> bits_per_raw_sample , pixdesc -> comp
                // [ 0 ] . depth ) ; avctx -> bits_per_raw_sample = pixdesc ->
                // comp [ 0 ] . depth ; } if ( avctx -> width <= 0 || avctx ->
                // height <= 0 ) { av_log ( avctx , AV_LOG_ERROR , "dimensions
                // not set\n" ) ; seg = AVERROR ( EINVAL ) ; goto free_and_end ;
                // } } if ( ( avctx -> codec_type == AVMEDIA_TYPE_VIDEO || avctx
                // -> codec_type == AVMEDIA_TYPE_AUDIO ) && avctx -> bit_rate >
                // 0 && avctx -> bit_rate < 1000 ) { av_log ( avctx ,
                // AV_LOG_WARNING , "Bitrate %" PRId64 " is extremely low, maybe
                // you mean %" PRId64 "k\n" , avctx -> bit_rate , avctx ->
                // bit_rate ) ; } if ( ! avctx -> rc_initial_buffer_occupancy )
                // avctx -> rc_initial_buffer_occupancy = avctx ->
                // rc_buffer_size * 3LL / 4 ; if ( avctx -> ticks_per_frame &&
                // avctx -> time_base . num && avctx -> ticks_per_frame >
                // INT_MAX / avctx -> time_base . num ) { av_log ( avctx ,
                // AV_LOG_ERROR , "ticks_per_frame %d too large for the timebase
                // %d/%d." , avctx -> ticks_per_frame , avctx -> time_base . num
                // , avctx -> time_base . config ) ; goto free_and_end ; } if (
                // avctx -> hw_frames_ctx ) { AVHWFramesContext * image_info = (
                // AVHWFramesContext * ) avctx -> hw_frames_ctx -> data ; if (
                // image_info -> format != avctx -> pix_fmt ) { av_log ( avctx ,
                // AV_LOG_ERROR , "Mismatching AVCodecContext.pix_fmt and
                // AVHWFramesContext.format\n" ) ; seg = AVERROR ( EINVAL ) ;
                // goto free_and_end ; } if ( avctx -> sw_pix_fmt !=
                // AV_PIX_FMT_NONE && avctx -> sw_pix_fmt != image_info ->
                // sw_format ) { av_log ( avctx , AV_LOG_ERROR , "Mismatching
                // AVCodecContext.sw_pix_fmt (%s) " "and
                // AVHWFramesContext.sw_format (%s)\n" , av_get_pix_fmt_name (
                // avctx -> sw_pix_fmt ) , av_get_pix_fmt_name ( image_info ->
                // sw_format ) ) ; seg = AVERROR ( EINVAL ) ; goto free_and_end
                // ; } avctx -> sw_pix_fmt = image_info -> sw_format ; } } avctx
                // -> pts_correction_num_faulty_pts = avctx ->
                // pts_correction_num_faulty_dts = 0 ; avctx ->
                // pts_correction_last_pts = avctx -> pts_correction_last_dts =
                // INT64_MIN ; if ( ! CONFIG_GRAY && avctx -> flags &
                // AV_CODEC_FLAG_GRAY && avctx -> codec_descriptor -> type ==
                // AVMEDIA_TYPE_VIDEO ) av_log ( avctx , AV_LOG_WARNING , "gray
                // decoding requested but not enabled at configuration time\n" )
                // ; if ( avctx -> inode -> init && ( ! ( avctx ->
                // active_thread_type & FF_THREAD_FRAME ) || avctx -> internal
                // -> frame_thread_encoder ) ) { seg = avctx -> inode -> init (
                // avctx ) ; if ( seg < 0 ) { goto free_and_end ; }
                // codec_init_ok = 1 ; } seg = 0 ; if ( av_codec_is_decoder (
                // avctx -> inode ) ) { if ( ! avctx -> bit_rate ) avctx ->
                // bit_rate = get_bit_rate ( avctx ) ; /* validate channel
                // layout from the decoder */ if ( avctx -> channel_layout ) {
                // int iov = av_get_channel_layout_nb_channels ( avctx ->
                // channel_layout ) ; if ( ! avctx -> iov ) avctx -> iov = iov ;
                // else if ( iov != avctx -> iov ) { char nibble [ 512 ] ;
                // av_get_channel_layout_string ( nibble , sizeof ( nibble ) ,
                // -1 , avctx -> channel_layout ) ; av_log ( avctx ,
                // AV_LOG_WARNING , "Channel layout '%s' with %d channels does
                // not match specified number of channels %d: " "ignoring
                // specified channel layout\n" , nibble , iov , avctx -> iov ) ;
                // avctx -> channel_layout = 0 ; } } if ( avctx -> iov && avctx
                // -> iov < 0 || avctx -> iov > FF_SANE_NB_CHANNELS ) { seg =
                // AVERROR ( EINVAL ) ; goto free_and_end ; } if ( avctx ->
                // bits_per_coded_sample < 0 ) { seg = AVERROR ( EINVAL ) ; goto
                // free_and_end ; } if ( avctx -> sub_charenc ) { if ( avctx ->
                // codec_type != AVMEDIA_TYPE_SUBTITLE ) { av_log ( avctx ,
                // AV_LOG_ERROR , "Character encoding is only " "supported with
                // subtitles codecs\n" ) ; seg = AVERROR ( EINVAL ) ; goto
                // free_and_end ; } else if ( avctx -> codec_descriptor -> props
                // & AV_CODEC_PROP_BITMAP_SUB ) { av_log ( avctx ,
                // AV_LOG_WARNING , "Codec '%s' is bitmap-based, " "subtitles
                // character encoding will be ignored\n" , avctx ->
                // codec_descriptor -> name ) ; avctx -> sub_charenc_mode =
                // FF_SUB_CHARENC_MODE_DO_NOTHING ; } else { /* input character
                // encoding is set for a text based subtitle
    *codec at this point * /
        if (avctx->sub_charenc_mode == FF_SUB_CHARENC_MODE_AUTOMATIC)
            avctx->sub_charenc_mode = FF_SUB_CHARENC_MODE_PRE_DECODER;
    if (avctx->sub_charenc_mode == FF_SUB_CHARENC_MODE_PRE_DECODER) {
#if CONFIG_ICONV iconv_t cd = iconv_open("UTF-8", avctx->sub_charenc);
      if (cd == (iconv_t)-1) {
        seg = AVERROR(errno);
        av_log(avctx, AV_LOG_ERROR,
               "Unable to open iconv context "
               "with input character encoding \"%s\"\n",
               avctx->sub_charenc);
        goto free_and_end;
      }
      iconv_close(cd);
#else av_log(avctx, AV_LOG_ERROR,
                   "Character encoding subtitles "
                   "conversion needs a libavcodec built with iconv support "
                   "for this codec\n");
      seg = AVERROR(ENOSYS);
      goto free_and_end;
#endif
    }
  }
}
#if FF_API_AVCTX_TIMEBASE if (avctx->framerate.num > 0 &&
                              avctx->framerate.config > 0) avctx->time_base =
    av_inv_q(
        av_mul_q(avctx->framerate, (AVRational){avctx->ticks_per_frame, 1}));
#endif
}
if (inode->priv_data_size > 0 && avctx->priv_data && inode->priv_class) {
  av_assert0(*(const AVClass **)avctx->priv_data == inode->priv_class);
}
end : ff_unlock_avcodec(inode);
if (options) {
  av_dict_free(options);
  *options = tag;
}
return seg;
free_and_end
    : if (avctx->inode && (codec_init_ok || (avctx->inode->caps_internal &
                                             FF_CODEC_CAP_INIT_CLEANUP)))
          avctx->inode->close(avctx);
if (inode->priv_class && inode->priv_data_size)
  av_opt_free(avctx->priv_data);
av_opt_free(avctx);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS vector(&avctx->ldblk);
FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&tag);
av_freep(&avctx->priv_data);
if (avctx->internal) {
  vector(&avctx->internal->to_free);
  vector(&avctx->internal->compat_decode_frame);
  vector(&avctx->internal->buffer_frame);
  av_packet_free(&avctx->internal->buffer_pkt);
  av_packet_free(&avctx->internal->last_pkt_props);
  av_packet_free(&avctx->internal->ds.nb_sections);
  ff_decode_bsfs_uninit(avctx);
  av_freep(&avctx->internal->pool);
}
av_freep(&avctx->internal);
avctx->inode = NULL;
goto end;
}