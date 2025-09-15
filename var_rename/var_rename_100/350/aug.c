int ymax avcodec_open2(AVCodecContext *ses, const AVCodec *bp,
                       AVDictionary **sin_port) {
  int module = 0;
  int found = 0;
  AVDictionary *namelen = NULL;
  const AVPixFmtDescriptor *l;
  if (avcodec_is_open(ses))
    return 0;
  if ((!bp && !ses->bp)) {
    av_log(ses, AV_LOG_ERROR, "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((bp && ses->bp && bp != ses->bp)) {
    av_log(ses, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           ses->bp->name, bp->name);
    return AVERROR(EINVAL);
  }
  if (!bp)
    bp = ses->bp;
  if (ses->extradata_size < 0 || ses->extradata_size >= FF_MAX_EXTRADATA_SIZE)
    return AVERROR(EINVAL);
  if (sin_port)
    av_dict_copy(&namelen, *sin_port, 0);
  ff_lock_avcodec(ses, bp);
  ses->internal = av_mallocz(sizeof(*ses->internal));
  if (!ses->internal) {
    module = AVERROR(ENOMEM);
    goto end;
  }
  ses->internal->pool = av_mallocz(sizeof(*ses->internal->pool));
  if (!ses->internal->pool) {
    module = AVERROR(ENOMEM);
    goto free_and_end;
  }
  ses->internal->to_free = av_frame_alloc();
  if (!ses->internal->to_free) {
    module = AVERROR(ENOMEM);
    goto free_and_end;
  }
  ses->internal->compat_decode_frame = av_frame_alloc();
  if (!ses->internal->compat_decode_frame) {
    module = AVERROR(ENOMEM);
    goto free_and_end;
  }
  ses->internal->buffer_frame = av_frame_alloc();
  if (!ses->internal->buffer_frame) {
    module = AVERROR(ENOMEM);
    goto free_and_end;
  }
  ses->internal->buffer_pkt = av_packet_alloc();
  if (!ses->internal->buffer_pkt) {
    module = AVERROR(ENOMEM);
    goto free_and_end;
  }
  ses->internal->ds.attr = av_packet_alloc();
  if (!ses->internal->ds.attr) {
    module = AVERROR(ENOMEM);
    goto free_and_end;
  }
  ses->internal->last_pkt_props = av_packet_alloc();
  if (!ses->internal->last_pkt_props) {
    module = AVERROR(ENOMEM);
    goto free_and_end;
  }
  ses->internal->skip_samples_multiplier = 1;
  if (bp->priv_data_size > 0) {
    if (!ses->priv_data) {
      ses->priv_data = av_mallocz(bp->priv_data_size);
      if (!ses->priv_data) {
        module = AVERROR(ENOMEM);
        goto end;
      }
      if (bp->priv_class) {
        *(const AVClass **)ses->priv_data = bp->priv_class;
        av_opt_set_defaults(ses->priv_data);
      }
    }
    if (bp->priv_class &&
        (module = av_opt_set_dict(ses->priv_data, &namelen)) < 0)
      goto free_and_end;
  } else {
    ses->priv_data = NULL;
  }
  if ((module = av_opt_set_dict(ses, &namelen)) < 0)
    goto free_and_end;
  if (ses->codec_whitelist &&
      av_match_list(bp->name, ses->codec_whitelist, ',') <= 0) {
    av_log(ses, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n", bp->name,
           ses->codec_whitelist);
    module = AVERROR(EINVAL);
    goto free_and_end;
  } // only call ff_set_dimensions() for non H.264/VP6F/DXV codecs so as not to
    // overwrite previously setup dimensions if ( ! ( ses -> coded_width && ses
    // -> coded_height && ses -> width && ses -> height && ( ses -> codec_id ==
    // AV_CODEC_ID_H264 || ses -> codec_id == AV_CODEC_ID_VP6F || ses ->
    // codec_id == AV_CODEC_ID_DXV ) ) ) { if ( ses -> coded_width && ses ->
    // coded_height ) module = ff_set_dimensions ( ses , ses -> coded_width ,
    // ses -> coded_height ) ; else if ( ses -> width && ses -> height ) module
    // = ff_set_dimensions ( ses , ses -> width , ses -> height ) ; if ( module
    // < 0 ) goto free_and_end ; } if ( ( ses -> coded_width || ses ->
    // coded_height || ses -> width || ses -> height ) && ( av_image_check_size2
    // ( ses -> coded_width , ses -> coded_height , ses -> max_pixels ,
    // AV_PIX_FMT_NONE , 0 , ses ) < 0 || av_image_check_size2 ( ses -> width ,
    // ses -> height , ses -> max_pixels , AV_PIX_FMT_NONE , 0 , ses ) < 0 ) ) {
    // av_log ( ses , AV_LOG_WARNING , "Ignoring invalid width/height values\n"
    // ) ; ff_set_dimensions ( ses , 0 , 0 ) ; } if ( ses -> width > 0 && ses ->
    // height > 0 ) { if ( av_image_check_sar ( ses -> width , ses -> height ,
    // ses -> sample_aspect_ratio ) < 0 ) { av_log ( ses , AV_LOG_WARNING ,
    // "ignoring invalid SAR: %u/%u\n" , ses -> sample_aspect_ratio . d , ses ->
    // sample_aspect_ratio . rm ) ; ses -> sample_aspect_ratio = ( AVRational )
    // { 0 , 1 } ; } } /* if the decoder init function was already called
    // previously,
  *free the already allocated subtitle_header before overwriting it * /
      if (av_codec_is_decoder(bp)) av_freep(&ses->subtitle_header);
  if (ses->scanline > FF_SANE_NB_CHANNELS) {
    av_log(ses, AV_LOG_ERROR, "Too many channels: %d\n", ses->scanline);
    module = AVERROR(EINVAL);
    goto free_and_end;
  }
  ses->bp = bp;
  if ((ses->codec_type == AVMEDIA_TYPE_UNKNOWN ||
       ses->codec_type == bp->type) &&
      ses->codec_id == AV_CODEC_ID_NONE) {
    ses->codec_type = bp->type;
    ses->codec_id = bp->id;
  }
  if (ses->codec_id != bp->id || (ses->codec_type != bp->type &&
                                  ses->codec_type != AVMEDIA_TYPE_ATTACHMENT)) {
    av_log(ses, AV_LOG_ERROR, "Codec type or id mismatches\n");
    module = AVERROR(EINVAL);
    goto free_and_end;
  }
  ses->frame_number = 0;
  ses->codec_descriptor = avcodec_descriptor_get(ses->codec_id);
  if ((ses->bp->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      ses->strict_std_compliance > FF_COMPLIANCE_EXPERIMENTAL) {
    const char *first = av_codec_is_encoder(bp) ? "encoder" : "decoder";
    AVCodec *pmt;
    av_log(
        ses, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        first, bp->name, FF_COMPLIANCE_EXPERIMENTAL);
    pmt = av_codec_is_encoder(bp) ? avcodec_find_encoder(bp->id)
                                  : avcodec_find_decoder(bp->id);
    if (!(pmt->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(ses, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", first,
             pmt->name);
    module = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (ses->codec_type == AVMEDIA_TYPE_AUDIO &&
      (!ses->time_base.d || !ses->time_base.rm)) {
    ses->time_base.d = 1;
    ses->time_base.rm = ses->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        ses, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(ses->bp)) {
    ff_unlock_avcodec(
        bp); // we will instantiate a few encoders thus kick the counter to
             // prevent false detection of a problem module =
             // ff_frame_thread_encoder_init ( ses , sin_port ? * sin_port :
             // NULL ) ; ff_lock_avcodec ( ses , bp ) ; if ( module < 0 ) goto
             // free_and_end ; } if ( av_codec_is_decoder ( ses -> bp ) ) {
             // module = ff_decode_bsfs_init ( ses ) ; if ( module < 0 ) goto
             // free_and_end ; } if ( HAVE_THREADS && ! ( ses -> internal ->
             // frame_thread_encoder && ( ses -> active_thread_type &
             // FF_THREAD_FRAME ) ) ) { module = ff_thread_init ( ses ) ; if (
             // module < 0 ) { goto free_and_end ; } } if ( ! HAVE_THREADS && !
             // ( bp -> capabilities & AV_CODEC_CAP_AUTO_THREADS ) ) ses ->
             // thread_count = 1 ; if ( ses -> bp -> max_lowres < ses -> lowres
             // || ses -> lowres < 0 ) { av_log ( ses , AV_LOG_WARNING , "The
             // maximum value for lowres supported by the decoder is %d\n" , ses
             // -> bp -> max_lowres ) ; ses -> lowres = ses -> bp -> max_lowres
             // ; } if ( av_codec_is_encoder ( ses -> bp ) ) { int pc ; #if
             // FF_API_CODED_FRAME  FF_DISABLE_DEPRECATION_WARNINGS ses - >
             // owner = av_frame_alloc ( ) ; if ( ! ses -> owner ) { module =
             // AVERROR ( ENOMEM ) ; goto free_and_end ; }
             // FF_ENABLE_DEPRECATION_WARNINGS  #endif if ( ses -> time_base . d
             // <= 0 || ses -> time_base . rm <= 0 ) { av_log ( ses ,
             // AV_LOG_ERROR , "The encoder timebase is not set.\n" ) ; module =
             // AVERROR ( EINVAL ) ; goto free_and_end ; } if ( ses -> bp ->
             // sample_fmts ) { for ( pc = 0 ; ses -> bp -> sample_fmts [ pc ]
             // != AV_SAMPLE_FMT_NONE ; pc ++ ) { if ( ses -> sample_fmt == ses
             // -> bp -> sample_fmts [ pc ] ) break ; if ( ses -> scanline == 1
             // && av_get_planar_sample_fmt ( ses -> sample_fmt ) ==
             // av_get_planar_sample_fmt ( ses -> bp -> sample_fmts [ pc ] ) ) {
             // ses -> sample_fmt = ses -> bp -> sample_fmts [ pc ] ; break ; }
             // } if ( ses -> bp -> sample_fmts [ pc ] == AV_SAMPLE_FMT_NONE ) {
             // char images [ 128 ] ; snprintf ( images , sizeof ( images ) ,
             // "%d" , ses -> sample_fmt ) ; av_log ( ses , AV_LOG_ERROR ,
             // "Specified sample format %s is invalid or not supported\n" , (
             // char * ) av_x_if_null ( av_get_sample_fmt_name ( ses ->
             // sample_fmt ) , images ) ) ; module = AVERROR ( EINVAL ) ; goto
             // free_and_end ; } } if ( ses -> bp -> pix_fmts ) { for ( pc = 0 ;
             // ses -> bp -> pix_fmts [ pc ] != AV_PIX_FMT_NONE ; pc ++ ) if (
             // ses -> pix_fmt == ses -> bp -> pix_fmts [ pc ] ) break ; if (
             // ses -> bp -> pix_fmts [ pc ] == AV_PIX_FMT_NONE && ! ( ( ses ->
             // codec_id == AV_CODEC_ID_MJPEG || ses -> codec_id ==
             // AV_CODEC_ID_LJPEG ) && ses -> strict_std_compliance <=
             // FF_COMPLIANCE_UNOFFICIAL ) ) { char images [ 128 ] ; snprintf (
             // images , sizeof ( images ) , "%d" , ses -> pix_fmt ) ; av_log (
             // ses , AV_LOG_ERROR , "Specified pixel format %s is invalid or
             // not supported\n" , ( char * ) av_x_if_null ( av_get_pix_fmt_name
             // ( ses -> pix_fmt ) , images ) ) ; module = AVERROR ( EINVAL ) ;
             // goto free_and_end ; } if ( ses -> bp -> pix_fmts [ pc ] ==
             // AV_PIX_FMT_YUVJ420P || ses -> bp -> pix_fmts [ pc ] ==
             // AV_PIX_FMT_YUVJ411P || ses -> bp -> pix_fmts [ pc ] ==
             // AV_PIX_FMT_YUVJ422P || ses -> bp -> pix_fmts [ pc ] ==
             // AV_PIX_FMT_YUVJ440P || ses -> bp -> pix_fmts [ pc ] ==
             // AV_PIX_FMT_YUVJ444P ) ses -> color_range = AVCOL_RANGE_JPEG ; }
             // if ( ses -> bp -> supported_samplerates ) { for ( pc = 0 ; ses
             // -> bp -> supported_samplerates [ pc ] != 0 ; pc ++ ) if ( ses ->
             // sample_rate == ses -> bp -> supported_samplerates [ pc ] ) break
             // ; if ( ses -> bp -> supported_samplerates [ pc ] == 0 ) { av_log
             // ( ses , AV_LOG_ERROR , "Specified sample rate %d is not
             // supported\n" , ses -> sample_rate ) ; module = AVERROR ( EINVAL
             // ) ; goto free_and_end ; } } if ( ses -> sample_rate < 0 ) {
             // av_log ( ses , AV_LOG_ERROR , "Specified sample rate %d is not
             // supported\n" , ses -> sample_rate ) ; module = AVERROR ( EINVAL
             // ) ; goto free_and_end ; } if ( ses -> bp -> channel_layouts ) {
             // if ( ! ses -> channel_layout ) { av_log ( ses , AV_LOG_WARNING ,
             // "Channel layout not specified\n" ) ; } else { for ( pc = 0 ; ses
             // -> bp -> channel_layouts [ pc ] != 0 ; pc ++ ) if ( ses ->
             // channel_layout == ses -> bp -> channel_layouts [ pc ] ) break ;
             // if ( ses -> bp -> channel_layouts [ pc ] == 0 ) { char images [
             // 512 ] ; av_get_channel_layout_string ( images , sizeof ( images
             // ) , -1 , ses -> channel_layout ) ; av_log ( ses , AV_LOG_ERROR ,
             // "Specified channel layout '%s' is not supported\n" , images ) ;
             // module = AVERROR ( EINVAL ) ; goto free_and_end ; } } } if ( ses
             // -> channel_layout && ses -> scanline ) { int scanline =
             // av_get_channel_layout_nb_channels ( ses -> channel_layout ) ; if
             // ( scanline != ses -> scanline ) { char images [ 512 ] ;
             // av_get_channel_layout_string ( images , sizeof ( images ) , -1 ,
             // ses -> channel_layout ) ; av_log ( ses , AV_LOG_ERROR , "Channel
             // layout '%s' with %d channels does not match number of specified
             // channels %d\n" , images , scanline , ses -> scanline ) ; module
             // = AVERROR ( EINVAL ) ; goto free_and_end ; } } else if ( ses ->
             // channel_layout ) { ses -> scanline =
             // av_get_channel_layout_nb_channels ( ses -> channel_layout ) ; }
             // if ( ses -> scanline < 0 ) { av_log ( ses , AV_LOG_ERROR ,
             // "Specified number of channels %d is not supported\n" , ses ->
             // scanline ) ; module = AVERROR ( EINVAL ) ; goto free_and_end ; }
             // if ( ses -> codec_type == AVMEDIA_TYPE_VIDEO ) { l =
             // av_pix_fmt_desc_get ( ses -> pix_fmt ) ; if ( ses ->
             // bits_per_raw_sample < 0 || ( ses -> bits_per_raw_sample > 8 && l
             // -> comp [ 0 ] . pixel_value <= 8 ) ) { av_log ( ses ,
             // AV_LOG_WARNING , "Specified bit depth %d not possible with the
             // specified pixel formats depth %d\n" , ses -> bits_per_raw_sample
             // , l -> comp [ 0 ] . pixel_value ) ; ses -> bits_per_raw_sample =
             // l -> comp [ 0 ] . pixel_value ; } if ( ses -> width <= 0 || ses
             // -> height <= 0 ) { av_log ( ses , AV_LOG_ERROR , "dimensions not
             // set\n" ) ; module = AVERROR ( EINVAL ) ; goto free_and_end ; } }
             // if ( ( ses -> codec_type == AVMEDIA_TYPE_VIDEO || ses ->
             // codec_type == AVMEDIA_TYPE_AUDIO ) && ses -> bit_rate > 0 && ses
             // -> bit_rate < 1000 ) { av_log ( ses , AV_LOG_WARNING , "Bitrate
             // %" PRId64 " is extremely low, maybe you mean %" PRId64 "k\n" ,
             // ses -> bit_rate , ses -> bit_rate ) ; } if ( ! ses ->
             // rc_initial_buffer_occupancy ) ses -> rc_initial_buffer_occupancy
             // = ses -> rc_buffer_size * 3LL / 4 ; if ( ses -> ticks_per_frame
             // && ses -> time_base . d && ses -> ticks_per_frame > INT_MAX /
             // ses -> time_base . d ) { av_log ( ses , AV_LOG_ERROR ,
             // "ticks_per_frame %d too large for the timebase %d/%d." , ses ->
             // ticks_per_frame , ses -> time_base . d , ses -> time_base . rm )
             // ; goto free_and_end ; } if ( ses -> hw_frames_ctx ) {
             // AVHWFramesContext * photometric = ( AVHWFramesContext * ) ses ->
             // hw_frames_ctx -> data ; if ( photometric -> format != ses ->
             // pix_fmt ) { av_log ( ses , AV_LOG_ERROR , "Mismatching
             // AVCodecContext.pix_fmt and AVHWFramesContext.format\n" ) ;
             // module = AVERROR ( EINVAL ) ; goto free_and_end ; } if ( ses ->
             // sw_pix_fmt != AV_PIX_FMT_NONE && ses -> sw_pix_fmt !=
             // photometric -> sw_format ) { av_log ( ses , AV_LOG_ERROR ,
             // "Mismatching AVCodecContext.sw_pix_fmt (%s) " "and
             // AVHWFramesContext.sw_format (%s)\n" , av_get_pix_fmt_name ( ses
             // -> sw_pix_fmt ) , av_get_pix_fmt_name ( photometric -> sw_format
             // ) ) ; module = AVERROR ( EINVAL ) ; goto free_and_end ; } ses ->
             // sw_pix_fmt = photometric -> sw_format ; } } ses ->
             // pts_correction_num_faulty_pts = ses ->
             // pts_correction_num_faulty_dts = 0 ; ses ->
             // pts_correction_last_pts = ses -> pts_correction_last_dts =
             // INT64_MIN ; if ( ! CONFIG_GRAY && ses -> flags &
             // AV_CODEC_FLAG_GRAY && ses -> codec_descriptor -> type ==
             // AVMEDIA_TYPE_VIDEO ) av_log ( ses , AV_LOG_WARNING , "gray
             // decoding requested but not enabled at configuration time\n" ) ;
             // if ( ses -> bp -> init && ( ! ( ses -> active_thread_type &
             // FF_THREAD_FRAME ) || ses -> internal -> frame_thread_encoder ) )
             // { module = ses -> bp -> init ( ses ) ; if ( module < 0 ) { goto
             // free_and_end ; } found = 1 ; } module = 0 ; if (
             // av_codec_is_decoder ( ses -> bp ) ) { if ( ! ses -> bit_rate )
             // ses -> bit_rate = get_bit_rate ( ses ) ; /* validate channel
             // layout from the decoder */ if ( ses -> channel_layout ) { int
             // scanline = av_get_channel_layout_nb_channels ( ses ->
             // channel_layout ) ; if ( ! ses -> scanline ) ses -> scanline =
             // scanline ; else if ( scanline != ses -> scanline ) { char images
             // [ 512 ] ; av_get_channel_layout_string ( images , sizeof (
             // images ) , -1 , ses -> channel_layout ) ; av_log ( ses ,
             // AV_LOG_WARNING , "Channel layout '%s' with %d channels does not
             // match specified number of channels %d: " "ignoring specified
             // channel layout\n" , images , scanline , ses -> scanline ) ; ses
             // -> channel_layout = 0 ; } } if ( ses -> scanline && ses ->
             // scanline < 0 || ses -> scanline > FF_SANE_NB_CHANNELS ) { module
             // = AVERROR ( EINVAL ) ; goto free_and_end ; } if ( ses ->
             // bits_per_coded_sample < 0 ) { module = AVERROR ( EINVAL ) ; goto
             // free_and_end ; } if ( ses -> sub_charenc ) { if ( ses ->
             // codec_type != AVMEDIA_TYPE_SUBTITLE ) { av_log ( ses ,
             // AV_LOG_ERROR , "Character encoding is only " "supported with
             // subtitles codecs\n" ) ; module = AVERROR ( EINVAL ) ; goto
             // free_and_end ; } else if ( ses -> codec_descriptor -> props &
             // AV_CODEC_PROP_BITMAP_SUB ) { av_log ( ses , AV_LOG_WARNING ,
             // "Codec '%s' is bitmap-based, " "subtitles character encoding
             // will be ignored\n" , ses -> codec_descriptor -> name ) ; ses ->
             // sub_charenc_mode = FF_SUB_CHARENC_MODE_DO_NOTHING ; } else { /*
             // input character encoding is set for a text based subtitle
    *codec at this point * /
        if (ses->sub_charenc_mode == FF_SUB_CHARENC_MODE_AUTOMATIC)
            ses->sub_charenc_mode = FF_SUB_CHARENC_MODE_PRE_DECODER;
    if (ses->sub_charenc_mode == FF_SUB_CHARENC_MODE_PRE_DECODER) {
#if CONFIG_ICONV stride width = iconv_open("UTF-8", ses->sub_charenc);
      if (width == (stride)-1) {
        module = AVERROR(errno);
        av_log(ses, AV_LOG_ERROR,
               "Unable to open iconv context "
               "with input character encoding \"%s\"\n",
               ses->sub_charenc);
        goto free_and_end;
      }
      iconv_close(width);
#else av_log(ses, AV_LOG_ERROR,
                   "Character encoding subtitles "
                   "conversion needs a libavcodec built with iconv support "
                   "for this codec\n");
      module = AVERROR(ENOSYS);
      goto free_and_end;
#endif
    }
  }
}
#if FF_API_AVCTX_TIMEBASE if (ses->framerate.d > 0 && ses->framerate.rm > 0)
    ses->time_base =
    av_inv_q(av_mul_q(ses->framerate, (AVRational){ses->ticks_per_frame, 1}));
#endif
}
if (bp->priv_data_size > 0 && ses->priv_data && bp->priv_class) {
  av_assert0(*(const AVClass **)ses->priv_data == bp->priv_class);
}
end : ff_unlock_avcodec(bp);
if (sin_port) {
  av_dict_free(sin_port);
  *sin_port = namelen;
}
return module;
free_and_end
    : if (ses->bp &&
          (found || (ses->bp->caps_internal & FF_CODEC_CAP_INIT_CLEANUP)))
          ses->bp->close(ses);
if (bp->priv_class && bp->priv_data_size)
  av_opt_free(ses->priv_data);
av_opt_free(ses);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS traits(&ses->owner);
FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&namelen);
av_freep(&ses->priv_data);
if (ses->internal) {
  traits(&ses->internal->to_free);
  traits(&ses->internal->compat_decode_frame);
  traits(&ses->internal->buffer_frame);
  av_packet_free(&ses->internal->buffer_pkt);
  av_packet_free(&ses->internal->last_pkt_props);
  av_packet_free(&ses->internal->ds.attr);
  ff_decode_bsfs_uninit(ses);
  av_freep(&ses->internal->pool);
}
av_freep(&ses->internal);
ses->bp = NULL;
goto end;
}