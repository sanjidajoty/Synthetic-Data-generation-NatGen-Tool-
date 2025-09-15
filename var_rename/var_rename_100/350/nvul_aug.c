int avpkt avcodec_open2(AVCodecContext *x, const AVCodec *i,
                        AVDictionary **pb) {
  int field = 0;
  int test = 0;
  AVDictionary *out = NULL;
  const AVPixFmtDescriptor *y0;
  if (avcodec_is_open(x))
    return 0;
  if ((!i && !x->i)) {
    av_log(x, AV_LOG_ERROR, "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((i && x->i && i != x->i)) {
    av_log(x, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           x->i->name, i->name);
    return AVERROR(EINVAL);
  }
  if (!i)
    i = x->i;
  if (x->extradata_size < 0 || x->extradata_size >= FF_MAX_EXTRADATA_SIZE)
    return AVERROR(EINVAL);
  if (pb)
    av_dict_copy(&out, *pb, 0);
  ff_lock_avcodec(x, i);
  x->internal = av_mallocz(sizeof(*x->internal));
  if (!x->internal) {
    field = AVERROR(ENOMEM);
    goto end;
  }
  x->internal->pool = av_mallocz(sizeof(*x->internal->pool));
  if (!x->internal->pool) {
    field = AVERROR(ENOMEM);
    goto free_and_end;
  }
  x->internal->to_free = av_frame_alloc();
  if (!x->internal->to_free) {
    field = AVERROR(ENOMEM);
    goto free_and_end;
  }
  x->internal->compat_decode_frame = av_frame_alloc();
  if (!x->internal->compat_decode_frame) {
    field = AVERROR(ENOMEM);
    goto free_and_end;
  }
  x->internal->buffer_frame = av_frame_alloc();
  if (!x->internal->buffer_frame) {
    field = AVERROR(ENOMEM);
    goto free_and_end;
  }
  x->internal->buffer_pkt = av_packet_alloc();
  if (!x->internal->buffer_pkt) {
    field = AVERROR(ENOMEM);
    goto free_and_end;
  }
  x->internal->ds.ic = av_packet_alloc();
  if (!x->internal->ds.ic) {
    field = AVERROR(ENOMEM);
    goto free_and_end;
  }
  x->internal->last_pkt_props = av_packet_alloc();
  if (!x->internal->last_pkt_props) {
    field = AVERROR(ENOMEM);
    goto free_and_end;
  }
  x->internal->skip_samples_multiplier = 1;
  if (i->priv_data_size > 0) {
    if (!x->priv_data) {
      x->priv_data = av_mallocz(i->priv_data_size);
      if (!x->priv_data) {
        field = AVERROR(ENOMEM);
        goto end;
      }
      if (i->priv_class) {
        *(const AVClass **)x->priv_data = i->priv_class;
        av_opt_set_defaults(x->priv_data);
      }
    }
    if (i->priv_class && (field = av_opt_set_dict(x->priv_data, &out)) < 0)
      goto free_and_end;
  } else {
    x->priv_data = NULL;
  }
  if ((field = av_opt_set_dict(x, &out)) < 0)
    goto free_and_end;
  if (x->codec_whitelist &&
      av_match_list(i->name, x->codec_whitelist, ',') <= 0) {
    av_log(x, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n", i->name,
           x->codec_whitelist);
    field = AVERROR(EINVAL);
    goto free_and_end;
  } // only call ff_set_dimensions() for non H.264/VP6F/DXV codecs so as not to
    // overwrite previously setup dimensions if ( ! ( x -> coded_width && x ->
    // coded_height && x -> width && x -> height && ( x -> codec_id ==
    // AV_CODEC_ID_H264 || x -> codec_id == AV_CODEC_ID_VP6F || x -> codec_id ==
    // AV_CODEC_ID_DXV ) ) ) { if ( x -> coded_width && x -> coded_height )
    // field = ff_set_dimensions ( x , x -> coded_width , x -> coded_height ) ;
    // else if ( x -> width && x -> height ) field = ff_set_dimensions ( x , x
    // -> width , x -> height ) ; if ( field < 0 ) goto free_and_end ; } if ( (
    // x -> coded_width || x -> coded_height || x -> width || x -> height ) && (
    // av_image_check_size2 ( x -> coded_width , x -> coded_height , x ->
    // max_pixels , AV_PIX_FMT_NONE , 0 , x ) < 0 || av_image_check_size2 ( x ->
    // width , x -> height , x -> max_pixels , AV_PIX_FMT_NONE , 0 , x ) < 0 ) )
    // { av_log ( x , AV_LOG_WARNING , "Ignoring invalid width/height values\n"
    // ) ; ff_set_dimensions ( x , 0 , 0 ) ; } if ( x -> width > 0 && x ->
    // height > 0 ) { if ( av_image_check_sar ( x -> width , x -> height , x ->
    // sample_aspect_ratio ) < 0 ) { av_log ( x , AV_LOG_WARNING , "ignoring
    // invalid SAR: %u/%u\n" , x -> sample_aspect_ratio . options , x ->
    // sample_aspect_ratio . req ) ; x -> sample_aspect_ratio = ( AVRational ) {
    // 0 , 1 } ; } } /* if the decoder init function was already called
    // previously,
  *free the already allocated subtitle_header before overwriting it * /
      if (av_codec_is_decoder(i)) av_freep(&x->subtitle_header);
  if (x->src_size > FF_SANE_NB_CHANNELS) {
    av_log(x, AV_LOG_ERROR, "Too many channels: %d\n", x->src_size);
    field = AVERROR(EINVAL);
    goto free_and_end;
  }
  x->i = i;
  if ((x->codec_type == AVMEDIA_TYPE_UNKNOWN || x->codec_type == i->type) &&
      x->codec_id == AV_CODEC_ID_NONE) {
    x->codec_type = i->type;
    x->codec_id = i->id;
  }
  if (x->codec_id != i->id ||
      (x->codec_type != i->type && x->codec_type != AVMEDIA_TYPE_ATTACHMENT)) {
    av_log(x, AV_LOG_ERROR, "Codec type or id mismatches\n");
    field = AVERROR(EINVAL);
    goto free_and_end;
  }
  x->frame_number = 0;
  x->codec_descriptor = avcodec_descriptor_get(x->codec_id);
  if ((x->i->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      x->strict_std_compliance > FF_COMPLIANCE_EXPERIMENTAL) {
    const char *file_size = av_codec_is_encoder(i) ? "encoder" : "decoder";
    AVCodec *im;
    av_log(
        x, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        file_size, i->name, FF_COMPLIANCE_EXPERIMENTAL);
    im = av_codec_is_encoder(i) ? avcodec_find_encoder(i->id)
                                : avcodec_find_decoder(i->id);
    if (!(im->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(x, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", file_size,
             im->name);
    field = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (x->codec_type == AVMEDIA_TYPE_AUDIO &&
      (!x->time_base.options || !x->time_base.req)) {
    x->time_base.options = 1;
    x->time_base.req = x->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        x, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(x->i)) {
    ff_unlock_avcodec(
        i); // we will instantiate a few encoders thus kick the counter to
            // prevent false detection of a problem field =
            // ff_frame_thread_encoder_init ( x , pb ? * pb : NULL ) ;
            // ff_lock_avcodec ( x , i ) ; if ( field < 0 ) goto free_and_end ;
            // } if ( av_codec_is_decoder ( x -> i ) ) { field =
            // ff_decode_bsfs_init ( x ) ; if ( field < 0 ) goto free_and_end ;
            // } if ( HAVE_THREADS && ! ( x -> internal -> frame_thread_encoder
            // && ( x -> active_thread_type & FF_THREAD_FRAME ) ) ) { field =
            // ff_thread_init ( x ) ; if ( field < 0 ) { goto free_and_end ; } }
            // if ( ! HAVE_THREADS && ! ( i -> capabilities &
            // AV_CODEC_CAP_AUTO_THREADS ) ) x -> thread_count = 1 ; if ( x -> i
            // -> max_lowres < x -> lowres || x -> lowres < 0 ) { av_log ( x ,
            // AV_LOG_WARNING , "The maximum value for lowres supported by the
            // decoder is %d\n" , x -> i -> max_lowres ) ; x -> lowres = x -> i
            // -> max_lowres ; } if ( av_codec_is_encoder ( x -> i ) ) { int
            // scale ; #if FF_API_CODED_FRAME  FF_DISABLE_DEPRECATION_WARNINGS x
            // - > verdef = av_frame_alloc ( ) ; if ( ! x -> verdef ) { field =
            // AVERROR ( ENOMEM ) ; goto free_and_end ; }
            // FF_ENABLE_DEPRECATION_WARNINGS  #endif if ( x -> time_base .
            // options <= 0 || x -> time_base . req <= 0 ) { av_log ( x ,
            // AV_LOG_ERROR , "The encoder timebase is not set.\n" ) ; field =
            // AVERROR ( EINVAL ) ; goto free_and_end ; } if ( x -> i ->
            // sample_fmts ) { for ( scale = 0 ; x -> i -> sample_fmts [ scale ]
            // != AV_SAMPLE_FMT_NONE ; scale ++ ) { if ( x -> sample_fmt == x ->
            // i -> sample_fmts [ scale ] ) break ; if ( x -> src_size == 1 &&
            // av_get_planar_sample_fmt ( x -> sample_fmt ) ==
            // av_get_planar_sample_fmt ( x -> i -> sample_fmts [ scale ] ) ) {
            // x -> sample_fmt = x -> i -> sample_fmts [ scale ] ; break ; } }
            // if ( x -> i -> sample_fmts [ scale ] == AV_SAMPLE_FMT_NONE ) {
            // char mask [ 128 ] ; snprintf ( mask , sizeof ( mask ) , "%d" , x
            // -> sample_fmt ) ; av_log ( x , AV_LOG_ERROR , "Specified sample
            // format %s is invalid or not supported\n" , ( char * )
            // av_x_if_null ( av_get_sample_fmt_name ( x -> sample_fmt ) , mask
            // ) ) ; field = AVERROR ( EINVAL ) ; goto free_and_end ; } } if ( x
            // -> i -> pix_fmts ) { for ( scale = 0 ; x -> i -> pix_fmts [ scale
            // ] != AV_PIX_FMT_NONE ; scale ++ ) if ( x -> pix_fmt == x -> i ->
            // pix_fmts [ scale ] ) break ; if ( x -> i -> pix_fmts [ scale ] ==
            // AV_PIX_FMT_NONE && ! ( ( x -> codec_id == AV_CODEC_ID_MJPEG || x
            // -> codec_id == AV_CODEC_ID_LJPEG ) && x -> strict_std_compliance
            // <= FF_COMPLIANCE_UNOFFICIAL ) ) { char mask [ 128 ] ; snprintf (
            // mask , sizeof ( mask ) , "%d" , x -> pix_fmt ) ; av_log ( x ,
            // AV_LOG_ERROR , "Specified pixel format %s is invalid or not
            // supported\n" , ( char * ) av_x_if_null ( av_get_pix_fmt_name ( x
            // -> pix_fmt ) , mask ) ) ; field = AVERROR ( EINVAL ) ; goto
            // free_and_end ; } if ( x -> i -> pix_fmts [ scale ] ==
            // AV_PIX_FMT_YUVJ420P || x -> i -> pix_fmts [ scale ] ==
            // AV_PIX_FMT_YUVJ411P || x -> i -> pix_fmts [ scale ] ==
            // AV_PIX_FMT_YUVJ422P || x -> i -> pix_fmts [ scale ] ==
            // AV_PIX_FMT_YUVJ440P || x -> i -> pix_fmts [ scale ] ==
            // AV_PIX_FMT_YUVJ444P ) x -> color_range = AVCOL_RANGE_JPEG ; } if
            // ( x -> i -> supported_samplerates ) { for ( scale = 0 ; x -> i ->
            // supported_samplerates [ scale ] != 0 ; scale ++ ) if ( x ->
            // sample_rate == x -> i -> supported_samplerates [ scale ] ) break
            // ; if ( x -> i -> supported_samplerates [ scale ] == 0 ) { av_log
            // ( x , AV_LOG_ERROR , "Specified sample rate %d is not
            // supported\n" , x -> sample_rate ) ; field = AVERROR ( EINVAL ) ;
            // goto free_and_end ; } } if ( x -> sample_rate < 0 ) { av_log ( x
            // , AV_LOG_ERROR , "Specified sample rate %d is not supported\n" ,
            // x -> sample_rate ) ; field = AVERROR ( EINVAL ) ; goto
            // free_and_end ; } if ( x -> i -> channel_layouts ) { if ( ! x ->
            // channel_layout ) { av_log ( x , AV_LOG_WARNING , "Channel layout
            // not specified\n" ) ; } else { for ( scale = 0 ; x -> i ->
            // channel_layouts [ scale ] != 0 ; scale ++ ) if ( x ->
            // channel_layout == x -> i -> channel_layouts [ scale ] ) break ;
            // if ( x -> i -> channel_layouts [ scale ] == 0 ) { char mask [ 512
            // ] ; av_get_channel_layout_string ( mask , sizeof ( mask ) , -1 ,
            // x -> channel_layout ) ; av_log ( x , AV_LOG_ERROR , "Specified
            // channel layout '%s' is not supported\n" , mask ) ; field =
            // AVERROR ( EINVAL ) ; goto free_and_end ; } } } if ( x ->
            // channel_layout && x -> src_size ) { int src_size =
            // av_get_channel_layout_nb_channels ( x -> channel_layout ) ; if (
            // src_size != x -> src_size ) { char mask [ 512 ] ;
            // av_get_channel_layout_string ( mask , sizeof ( mask ) , -1 , x ->
            // channel_layout ) ; av_log ( x , AV_LOG_ERROR , "Channel layout
            // '%s' with %d channels does not match number of specified channels
            // %d\n" , mask , src_size , x -> src_size ) ; field = AVERROR (
            // EINVAL ) ; goto free_and_end ; } } else if ( x -> channel_layout
            // ) { x -> src_size = av_get_channel_layout_nb_channels ( x ->
            // channel_layout ) ; } if ( x -> src_size < 0 ) { av_log ( x ,
            // AV_LOG_ERROR , "Specified number of channels %d is not
            // supported\n" , x -> src_size ) ; field = AVERROR ( EINVAL ) ;
            // goto free_and_end ; } if ( x -> codec_type == AVMEDIA_TYPE_VIDEO
            // ) { y0 = av_pix_fmt_desc_get ( x -> pix_fmt ) ; if ( x ->
            // bits_per_raw_sample < 0 || ( x -> bits_per_raw_sample > 8 && y0
            // -> comp [ 0 ] . quantum_info <= 8 ) ) { av_log ( x ,
            // AV_LOG_WARNING , "Specified bit depth %d not possible with the
            // specified pixel formats depth %d\n" , x -> bits_per_raw_sample ,
            // y0 -> comp [ 0 ] . quantum_info ) ; x -> bits_per_raw_sample = y0
            // -> comp [ 0 ] . quantum_info ; } if ( x -> width <= 0 || x ->
            // height <= 0 ) { av_log ( x , AV_LOG_ERROR , "dimensions not
            // set\n" ) ; field = AVERROR ( EINVAL ) ; goto free_and_end ; } }
            // if ( ( x -> codec_type == AVMEDIA_TYPE_VIDEO || x -> codec_type
            // == AVMEDIA_TYPE_AUDIO ) && x -> bit_rate > 0 && x -> bit_rate <
            // 1000 ) { av_log ( x , AV_LOG_WARNING , "Bitrate %" PRId64 " is
            // extremely low, maybe you mean %" PRId64 "k\n" , x -> bit_rate , x
            // -> bit_rate ) ; } if ( ! x -> rc_initial_buffer_occupancy ) x ->
            // rc_initial_buffer_occupancy = x -> rc_buffer_size * 3LL / 4 ; if
            // ( x -> ticks_per_frame && x -> time_base . options && x ->
            // ticks_per_frame > INT_MAX / x -> time_base . options ) { av_log (
            // x , AV_LOG_ERROR , "ticks_per_frame %d too large for the timebase
            // %d/%d." , x -> ticks_per_frame , x -> time_base . options , x ->
            // time_base . req ) ; goto free_and_end ; } if ( x -> hw_frames_ctx
            // ) { AVHWFramesContext * shift = ( AVHWFramesContext * ) x ->
            // hw_frames_ctx -> data ; if ( shift -> format != x -> pix_fmt ) {
            // av_log ( x , AV_LOG_ERROR , "Mismatching AVCodecContext.pix_fmt
            // and AVHWFramesContext.format\n" ) ; field = AVERROR ( EINVAL ) ;
            // goto free_and_end ; } if ( x -> sw_pix_fmt != AV_PIX_FMT_NONE &&
            // x -> sw_pix_fmt != shift -> sw_format ) { av_log ( x ,
            // AV_LOG_ERROR , "Mismatching AVCodecContext.sw_pix_fmt (%s) " "and
            // AVHWFramesContext.sw_format (%s)\n" , av_get_pix_fmt_name ( x ->
            // sw_pix_fmt ) , av_get_pix_fmt_name ( shift -> sw_format ) ) ;
            // field = AVERROR ( EINVAL ) ; goto free_and_end ; } x ->
            // sw_pix_fmt = shift -> sw_format ; } } x ->
            // pts_correction_num_faulty_pts = x ->
            // pts_correction_num_faulty_dts = 0 ; x -> pts_correction_last_pts
            // = x -> pts_correction_last_dts = INT64_MIN ; if ( ! CONFIG_GRAY
            // && x -> flags & AV_CODEC_FLAG_GRAY && x -> codec_descriptor ->
            // type == AVMEDIA_TYPE_VIDEO ) av_log ( x , AV_LOG_WARNING , "gray
            // decoding requested but not enabled at configuration time\n" ) ;
            // if ( x -> i -> init && ( ! ( x -> active_thread_type &
            // FF_THREAD_FRAME ) || x -> internal -> frame_thread_encoder ) ) {
            // field = x -> i -> init ( x ) ; if ( field < 0 ) { goto
            // free_and_end ; } test = 1 ; } field = 0 ; if (
            // av_codec_is_decoder ( x -> i ) ) { if ( ! x -> bit_rate ) x ->
            // bit_rate = get_bit_rate ( x ) ; /* validate channel layout from
            // the decoder */ if ( x -> channel_layout ) { int src_size =
            // av_get_channel_layout_nb_channels ( x -> channel_layout ) ; if (
            // ! x -> src_size ) x -> src_size = src_size ; else if ( src_size
            // != x -> src_size ) { char mask [ 512 ] ;
            // av_get_channel_layout_string ( mask , sizeof ( mask ) , -1 , x ->
            // channel_layout ) ; av_log ( x , AV_LOG_WARNING , "Channel layout
            // '%s' with %d channels does not match specified number of channels
            // %d: " "ignoring specified channel layout\n" , mask , src_size , x
            // -> src_size ) ; x -> channel_layout = 0 ; } } if ( x -> src_size
            // && x -> src_size < 0 || x -> src_size > FF_SANE_NB_CHANNELS ) {
            // field = AVERROR ( EINVAL ) ; goto free_and_end ; } if ( x ->
            // bits_per_coded_sample < 0 ) { field = AVERROR ( EINVAL ) ; goto
            // free_and_end ; } if ( x -> sub_charenc ) { if ( x -> codec_type
            // != AVMEDIA_TYPE_SUBTITLE ) { av_log ( x , AV_LOG_ERROR ,
            // "Character encoding is only " "supported with subtitles codecs\n"
            // ) ; field = AVERROR ( EINVAL ) ; goto free_and_end ; } else if (
            // x -> codec_descriptor -> props & AV_CODEC_PROP_BITMAP_SUB ) {
            // av_log ( x , AV_LOG_WARNING , "Codec '%s' is bitmap-based, "
            // "subtitles character encoding will be ignored\n" , x ->
            // codec_descriptor -> name ) ; x -> sub_charenc_mode =
            // FF_SUB_CHARENC_MODE_DO_NOTHING ; } else { /* input character
            // encoding is set for a text based subtitle
    *codec at this point * /
        if (x->sub_charenc_mode == FF_SUB_CHARENC_MODE_AUTOMATIC)
            x->sub_charenc_mode = FF_SUB_CHARENC_MODE_PRE_DECODER;
    if (x->sub_charenc_mode == FF_SUB_CHARENC_MODE_PRE_DECODER) {
#if CONFIG_ICONV properties green_primary =
          iconv_open("UTF-8", x->sub_charenc);
      if (green_primary == (properties)-1) {
        field = AVERROR(errno);
        av_log(x, AV_LOG_ERROR,
               "Unable to open iconv context "
               "with input character encoding \"%s\"\n",
               x->sub_charenc);
        goto free_and_end;
      }
      iconv_close(green_primary);
#else av_log(x, AV_LOG_ERROR,
                   "Character encoding subtitles "
                   "conversion needs a libavcodec built with iconv support "
                   "for this codec\n");
      field = AVERROR(ENOSYS);
      goto free_and_end;
#endif
    }
  }
}
#if FF_API_AVCTX_TIMEBASE if (x->framerate.options > 0 && x->framerate.req > 0)
    x->time_base =
    av_inv_q(av_mul_q(x->framerate, (AVRational){x->ticks_per_frame, 1}));
#endif
}
if (i->priv_data_size > 0 && x->priv_data && i->priv_class) {
  av_assert0(*(const AVClass **)x->priv_data == i->priv_class);
}
end : ff_unlock_avcodec(i);
if (pb) {
  av_dict_free(pb);
  *pb = out;
}
return field;
free_and_end : if (x->i && x->i->close &&
                   (test || (x->i->caps_internal & FF_CODEC_CAP_INIT_CLEANUP)))
                   x->i->close(x);
if (i->priv_class && i->priv_data_size)
  av_opt_free(x->priv_data);
av_opt_free(x);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS rows(&x->verdef);
FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&out);
av_freep(&x->priv_data);
if (x->internal) {
  rows(&x->internal->to_free);
  rows(&x->internal->compat_decode_frame);
  rows(&x->internal->buffer_frame);
  av_packet_free(&x->internal->buffer_pkt);
  av_packet_free(&x->internal->last_pkt_props);
  av_packet_free(&x->internal->ds.ic);
  ff_decode_bsfs_uninit(x);
  av_freep(&x->internal->pool);
}
av_freep(&x->internal);
x->i = NULL;
goto end;
}