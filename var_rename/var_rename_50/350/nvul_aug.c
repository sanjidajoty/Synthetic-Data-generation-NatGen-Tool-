int ptr avcodec_open2(AVCodecContext *planes, const AVCodec *address,
                      AVDictionary **prefix) {
  int ret = 0;
  int argv = 0;
  AVDictionary *scanline = NULL;
  const AVPixFmtDescriptor *pixdesc;
  if (avcodec_is_open(planes))
    return 0;
  if ((!address && !planes->address)) {
    av_log(planes, AV_LOG_ERROR, "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((address && planes->address && address != planes->address)) {
    av_log(planes, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           planes->address->name, address->name);
    return AVERROR(EINVAL);
  }
  if (!address)
    address = planes->address;
  if (planes->extradata_size < 0 ||
      planes->extradata_size >= FF_MAX_EXTRADATA_SIZE)
    return AVERROR(EINVAL);
  if (prefix)
    av_dict_copy(&scanline, *prefix, 0);
  ff_lock_avcodec(planes, address);
  planes->internal = av_mallocz(sizeof(*planes->internal));
  if (!planes->internal) {
    ret = AVERROR(ENOMEM);
    goto end;
  }
  planes->internal->pool = av_mallocz(sizeof(*planes->internal->pool));
  if (!planes->internal->pool) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  planes->internal->to_free = av_frame_alloc();
  if (!planes->internal->to_free) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  planes->internal->compat_decode_frame = av_frame_alloc();
  if (!planes->internal->compat_decode_frame) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  planes->internal->buffer_frame = av_frame_alloc();
  if (!planes->internal->buffer_frame) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  planes->internal->buffer_pkt = av_packet_alloc();
  if (!planes->internal->buffer_pkt) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  planes->internal->ds.list = av_packet_alloc();
  if (!planes->internal->ds.list) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  planes->internal->last_pkt_props = av_packet_alloc();
  if (!planes->internal->last_pkt_props) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  planes->internal->skip_samples_multiplier = 1;
  if (address->priv_data_size > 0) {
    if (!planes->priv_data) {
      planes->priv_data = av_mallocz(address->priv_data_size);
      if (!planes->priv_data) {
        ret = AVERROR(ENOMEM);
        goto end;
      }
      if (address->priv_class) {
        *(const AVClass **)planes->priv_data = address->priv_class;
        av_opt_set_defaults(planes->priv_data);
      }
    }
    if (address->priv_class &&
        (ret = av_opt_set_dict(planes->priv_data, &scanline)) < 0)
      goto free_and_end;
  } else {
    planes->priv_data = NULL;
  }
  if ((ret = av_opt_set_dict(planes, &scanline)) < 0)
    goto free_and_end;
  if (planes->codec_whitelist &&
      av_match_list(address->name, planes->codec_whitelist, ',') <= 0) {
    av_log(planes, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n",
           address->name, planes->codec_whitelist);
    ret = AVERROR(EINVAL);
    goto free_and_end;
  } // only call ff_set_dimensions() for non H.264/VP6F/DXV codecs so as not to
    // overwrite previously setup dimensions if ( ! ( planes -> coded_width &&
    // planes -> coded_height && planes -> width && planes -> height && ( planes
    // -> codec_id == AV_CODEC_ID_H264 || planes -> codec_id == AV_CODEC_ID_VP6F
    // || planes -> codec_id == AV_CODEC_ID_DXV ) ) ) { if ( planes ->
    // coded_width && planes -> coded_height ) ret = ff_set_dimensions ( planes
    // , planes -> coded_width , planes -> coded_height ) ; else if ( planes ->
    // width && planes -> height ) ret = ff_set_dimensions ( planes , planes ->
    // width , planes -> height ) ; if ( ret < 0 ) goto free_and_end ; } if ( (
    // planes -> coded_width || planes -> coded_height || planes -> width ||
    // planes -> height ) && ( av_image_check_size2 ( planes -> coded_width ,
    // planes -> coded_height , planes -> max_pixels , AV_PIX_FMT_NONE , 0 ,
    // planes ) < 0 || av_image_check_size2 ( planes -> width , planes -> height
    // , planes -> max_pixels , AV_PIX_FMT_NONE , 0 , planes ) < 0 ) ) { av_log
    // ( planes , AV_LOG_WARNING , "Ignoring invalid width/height values\n" ) ;
    // ff_set_dimensions ( planes , 0 , 0 ) ; } if ( planes -> width > 0 &&
    // planes -> height > 0 ) { if ( av_image_check_sar ( planes -> width ,
    // planes -> height , planes -> sample_aspect_ratio ) < 0 ) { av_log (
    // planes , AV_LOG_WARNING , "ignoring invalid SAR: %u/%u\n" , planes ->
    // sample_aspect_ratio . cnt , planes -> sample_aspect_ratio . net ) ;
    // planes -> sample_aspect_ratio = ( AVRational ) { 0 , 1 } ; } } /* if the
    // decoder init function was already called previously,
  *free the already allocated subtitle_header before overwriting it * /
      if (av_codec_is_decoder(address)) av_freep(&planes->subtitle_header);
  if (planes->channels > FF_SANE_NB_CHANNELS) {
    av_log(planes, AV_LOG_ERROR, "Too many channels: %d\n", planes->channels);
    ret = AVERROR(EINVAL);
    goto free_and_end;
  }
  planes->address = address;
  if ((planes->codec_type == AVMEDIA_TYPE_UNKNOWN ||
       planes->codec_type == address->type) &&
      planes->codec_id == AV_CODEC_ID_NONE) {
    planes->codec_type = address->type;
    planes->codec_id = address->id;
  }
  if (planes->codec_id != address->id ||
      (planes->codec_type != address->type &&
       planes->codec_type != AVMEDIA_TYPE_ATTACHMENT)) {
    av_log(planes, AV_LOG_ERROR, "Codec type or id mismatches\n");
    ret = AVERROR(EINVAL);
    goto free_and_end;
  }
  planes->frame_number = 0;
  planes->codec_descriptor = avcodec_descriptor_get(planes->codec_id);
  if ((planes->address->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      planes->strict_std_compliance > FF_COMPLIANCE_EXPERIMENTAL) {
    const char *codec_string =
        av_codec_is_encoder(address) ? "encoder" : "decoder";
    AVCodec *codec2;
    av_log(
        planes, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        codec_string, address->name, FF_COMPLIANCE_EXPERIMENTAL);
    codec2 = av_codec_is_encoder(address) ? avcodec_find_encoder(address->id)
                                          : avcodec_find_decoder(address->id);
    if (!(codec2->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(planes, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", codec_string,
             codec2->name);
    ret = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (planes->codec_type == AVMEDIA_TYPE_AUDIO &&
      (!planes->time_base.cnt || !planes->time_base.net)) {
    planes->time_base.cnt = 1;
    planes->time_base.net = planes->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        planes, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(planes->address)) {
    ff_unlock_avcodec(
        address); // we will instantiate a few encoders thus kick the counter to
                  // prevent false detection of a problem ret =
                  // ff_frame_thread_encoder_init ( planes , prefix ? * prefix :
                  // NULL ) ; ff_lock_avcodec ( planes , address ) ; if ( ret <
                  // 0 ) goto free_and_end ; } if ( av_codec_is_decoder ( planes
                  // -> address ) ) { ret = ff_decode_bsfs_init ( planes ) ; if
                  // ( ret < 0 ) goto free_and_end ; } if ( HAVE_THREADS && ! (
                  // planes -> internal -> frame_thread_encoder && ( planes ->
                  // active_thread_type & FF_THREAD_FRAME ) ) ) { ret =
                  // ff_thread_init ( planes ) ; if ( ret < 0 ) { goto
                  // free_and_end ; } } if ( ! HAVE_THREADS && ! ( address ->
                  // capabilities & AV_CODEC_CAP_AUTO_THREADS ) ) planes ->
                  // thread_count = 1 ; if ( planes -> address -> max_lowres <
                  // planes -> lowres || planes -> lowres < 0 ) { av_log (
                  // planes , AV_LOG_WARNING , "The maximum value for lowres
                  // supported by the decoder is %d\n" , planes -> address ->
                  // max_lowres ) ; planes -> lowres = planes -> address ->
                  // max_lowres ; } if ( av_codec_is_encoder ( planes -> address
                  // ) ) { int user_nodemask ; #if FF_API_CODED_FRAME
                  // FF_DISABLE_DEPRECATION_WARNINGS planes - > coded_frame =
                  // av_frame_alloc ( ) ; if ( ! planes -> coded_frame ) { ret =
                  // AVERROR ( ENOMEM ) ; goto free_and_end ; }
                  // FF_ENABLE_DEPRECATION_WARNINGS  #endif if ( planes ->
                  // time_base . cnt <= 0 || planes -> time_base . net <= 0 ) {
                  // av_log ( planes , AV_LOG_ERROR , "The encoder timebase is
                  // not set.\n" ) ; ret = AVERROR ( EINVAL ) ; goto
                  // free_and_end ; } if ( planes -> address -> sample_fmts ) {
                  // for ( user_nodemask = 0 ; planes -> address -> sample_fmts
                  // [ user_nodemask ] != AV_SAMPLE_FMT_NONE ; user_nodemask ++
                  // ) { if ( planes -> sample_fmt == planes -> address ->
                  // sample_fmts [ user_nodemask ] ) break ; if ( planes ->
                  // channels == 1 && av_get_planar_sample_fmt ( planes ->
                  // sample_fmt ) == av_get_planar_sample_fmt ( planes ->
                  // address -> sample_fmts [ user_nodemask ] ) ) { planes ->
                  // sample_fmt = planes -> address -> sample_fmts [
                  // user_nodemask ] ; break ; } } if ( planes -> address ->
                  // sample_fmts [ user_nodemask ] == AV_SAMPLE_FMT_NONE ) {
                  // char buf [ 128 ] ; snprintf ( buf , sizeof ( buf ) , "%d" ,
                  // planes -> sample_fmt ) ; av_log ( planes , AV_LOG_ERROR ,
                  // "Specified sample format %s is invalid or not supported\n"
                  // , ( char * ) av_x_if_null ( av_get_sample_fmt_name ( planes
                  // -> sample_fmt ) , buf ) ) ; ret = AVERROR ( EINVAL ) ; goto
                  // free_and_end ; } } if ( planes -> address -> pix_fmts ) {
                  // for ( user_nodemask = 0 ; planes -> address -> pix_fmts [
                  // user_nodemask ] != AV_PIX_FMT_NONE ; user_nodemask ++ ) if
                  // ( planes -> pix_fmt == planes -> address -> pix_fmts [
                  // user_nodemask ] ) break ; if ( planes -> address ->
                  // pix_fmts [ user_nodemask ] == AV_PIX_FMT_NONE && ! ( (
                  // planes -> codec_id == AV_CODEC_ID_MJPEG || planes ->
                  // codec_id == AV_CODEC_ID_LJPEG ) && planes ->
                  // strict_std_compliance <= FF_COMPLIANCE_UNOFFICIAL ) ) {
                  // char buf [ 128 ] ; snprintf ( buf , sizeof ( buf ) , "%d" ,
                  // planes -> pix_fmt ) ; av_log ( planes , AV_LOG_ERROR ,
                  // "Specified pixel format %s is invalid or not supported\n" ,
                  // ( char * ) av_x_if_null ( av_get_pix_fmt_name ( planes ->
                  // pix_fmt ) , buf ) ) ; ret = AVERROR ( EINVAL ) ; goto
                  // free_and_end ; } if ( planes -> address -> pix_fmts [
                  // user_nodemask ] == AV_PIX_FMT_YUVJ420P || planes -> address
                  // -> pix_fmts [ user_nodemask ] == AV_PIX_FMT_YUVJ411P ||
                  // planes -> address -> pix_fmts [ user_nodemask ] ==
                  // AV_PIX_FMT_YUVJ422P || planes -> address -> pix_fmts [
                  // user_nodemask ] == AV_PIX_FMT_YUVJ440P || planes -> address
                  // -> pix_fmts [ user_nodemask ] == AV_PIX_FMT_YUVJ444P )
                  // planes -> color_range = AVCOL_RANGE_JPEG ; } if ( planes ->
                  // address -> supported_samplerates ) { for ( user_nodemask =
                  // 0 ; planes -> address -> supported_samplerates [
                  // user_nodemask ] != 0 ; user_nodemask ++ ) if ( planes ->
                  // sample_rate == planes -> address -> supported_samplerates [
                  // user_nodemask ] ) break ; if ( planes -> address ->
                  // supported_samplerates [ user_nodemask ] == 0 ) { av_log (
                  // planes , AV_LOG_ERROR , "Specified sample rate %d is not
                  // supported\n" , planes -> sample_rate ) ; ret = AVERROR (
                  // EINVAL ) ; goto free_and_end ; } } if ( planes ->
                  // sample_rate < 0 ) { av_log ( planes , AV_LOG_ERROR ,
                  // "Specified sample rate %d is not supported\n" , planes ->
                  // sample_rate ) ; ret = AVERROR ( EINVAL ) ; goto
                  // free_and_end ; } if ( planes -> address -> channel_layouts
                  // ) { if ( ! planes -> channel_layout ) { av_log ( planes ,
                  // AV_LOG_WARNING , "Channel layout not specified\n" ) ; }
                  // else { for ( user_nodemask = 0 ; planes -> address ->
                  // channel_layouts [ user_nodemask ] != 0 ; user_nodemask ++ )
                  // if ( planes -> channel_layout == planes -> address ->
                  // channel_layouts [ user_nodemask ] ) break ; if ( planes ->
                  // address -> channel_layouts [ user_nodemask ] == 0 ) { char
                  // buf [ 512 ] ; av_get_channel_layout_string ( buf , sizeof (
                  // buf ) , -1 , planes -> channel_layout ) ; av_log ( planes ,
                  // AV_LOG_ERROR , "Specified channel layout '%s' is not
                  // supported\n" , buf ) ; ret = AVERROR ( EINVAL ) ; goto
                  // free_and_end ; } } } if ( planes -> channel_layout &&
                  // planes -> channels ) { int channels =
                  // av_get_channel_layout_nb_channels ( planes ->
                  // channel_layout ) ; if ( channels != planes -> channels ) {
                  // char buf [ 512 ] ; av_get_channel_layout_string ( buf ,
                  // sizeof ( buf ) , -1 , planes -> channel_layout ) ; av_log (
                  // planes , AV_LOG_ERROR , "Channel layout '%s' with %d
                  // channels does not match number of specified channels %d\n"
                  // , buf , channels , planes -> channels ) ; ret = AVERROR (
                  // EINVAL ) ; goto free_and_end ; } } else if ( planes ->
                  // channel_layout ) { planes -> channels =
                  // av_get_channel_layout_nb_channels ( planes ->
                  // channel_layout ) ; } if ( planes -> channels < 0 ) { av_log
                  // ( planes , AV_LOG_ERROR , "Specified number of channels %d
                  // is not supported\n" , planes -> channels ) ; ret = AVERROR
                  // ( EINVAL ) ; goto free_and_end ; } if ( planes ->
                  // codec_type == AVMEDIA_TYPE_VIDEO ) { pixdesc =
                  // av_pix_fmt_desc_get ( planes -> pix_fmt ) ; if ( planes ->
                  // bits_per_raw_sample < 0 || ( planes -> bits_per_raw_sample
                  // > 8 && pixdesc -> comp [ 0 ] . depth <= 8 ) ) { av_log (
                  // planes , AV_LOG_WARNING , "Specified bit depth %d not
                  // possible with the specified pixel formats depth %d\n" ,
                  // planes -> bits_per_raw_sample , pixdesc -> comp [ 0 ] .
                  // depth ) ; planes -> bits_per_raw_sample = pixdesc -> comp [
                  // 0 ] . depth ; } if ( planes -> width <= 0 || planes ->
                  // height <= 0 ) { av_log ( planes , AV_LOG_ERROR ,
                  // "dimensions not set\n" ) ; ret = AVERROR ( EINVAL ) ; goto
                  // free_and_end ; } } if ( ( planes -> codec_type ==
                  // AVMEDIA_TYPE_VIDEO || planes -> codec_type ==
                  // AVMEDIA_TYPE_AUDIO ) && planes -> bit_rate > 0 && planes ->
                  // bit_rate < 1000 ) { av_log ( planes , AV_LOG_WARNING ,
                  // "Bitrate %" PRId64 " is extremely low, maybe you mean %"
                  // PRId64 "k\n" , planes -> bit_rate , planes -> bit_rate ) ;
                  // } if ( ! planes -> rc_initial_buffer_occupancy ) planes ->
                  // rc_initial_buffer_occupancy = planes -> rc_buffer_size *
                  // 3LL / 4 ; if ( planes -> ticks_per_frame && planes ->
                  // time_base . cnt && planes -> ticks_per_frame > INT_MAX /
                  // planes -> time_base . cnt ) { av_log ( planes ,
                  // AV_LOG_ERROR , "ticks_per_frame %d too large for the
                  // timebase %d/%d." , planes -> ticks_per_frame , planes ->
                  // time_base . cnt , planes -> time_base . net ) ; goto
                  // free_and_end ; } if ( planes -> hw_frames_ctx ) {
                  // AVHWFramesContext * old_bit_depth = ( AVHWFramesContext * )
                  // planes -> hw_frames_ctx -> data ; if ( old_bit_depth ->
                  // format != planes -> pix_fmt ) { av_log ( planes ,
                  // AV_LOG_ERROR , "Mismatching AVCodecContext.pix_fmt and
                  // AVHWFramesContext.format\n" ) ; ret = AVERROR ( EINVAL ) ;
                  // goto free_and_end ; } if ( planes -> sw_pix_fmt !=
                  // AV_PIX_FMT_NONE && planes -> sw_pix_fmt != old_bit_depth ->
                  // sw_format ) { av_log ( planes , AV_LOG_ERROR , "Mismatching
                  // AVCodecContext.sw_pix_fmt (%s) " "and
                  // AVHWFramesContext.sw_format (%s)\n" , av_get_pix_fmt_name (
                  // planes -> sw_pix_fmt ) , av_get_pix_fmt_name (
                  // old_bit_depth -> sw_format ) ) ; ret = AVERROR ( EINVAL ) ;
                  // goto free_and_end ; } planes -> sw_pix_fmt = old_bit_depth
                  // -> sw_format ; } } planes -> pts_correction_num_faulty_pts
                  // = planes -> pts_correction_num_faulty_dts = 0 ; planes ->
                  // pts_correction_last_pts = planes -> pts_correction_last_dts
                  // = INT64_MIN ; if ( ! CONFIG_GRAY && planes -> flags &
                  // AV_CODEC_FLAG_GRAY && planes -> codec_descriptor -> type ==
                  // AVMEDIA_TYPE_VIDEO ) av_log ( planes , AV_LOG_WARNING ,
                  // "gray decoding requested but not enabled at configuration
                  // time\n" ) ; if ( planes -> address -> init && ( ! ( planes
                  // -> active_thread_type & FF_THREAD_FRAME ) || planes ->
                  // internal -> frame_thread_encoder ) ) { ret = planes ->
                  // address -> init ( planes ) ; if ( ret < 0 ) { goto
                  // free_and_end ; } argv = 1 ; } ret = 0 ; if (
                  // av_codec_is_decoder ( planes -> address ) ) { if ( ! planes
                  // -> bit_rate ) planes -> bit_rate = get_bit_rate ( planes )
                  // ; /* validate channel layout from the decoder */ if (
                  // planes -> channel_layout ) { int channels =
                  // av_get_channel_layout_nb_channels ( planes ->
                  // channel_layout ) ; if ( ! planes -> channels ) planes ->
                  // channels = channels ; else if ( channels != planes ->
                  // channels ) { char buf [ 512 ] ;
                  // av_get_channel_layout_string ( buf , sizeof ( buf ) , -1 ,
                  // planes -> channel_layout ) ; av_log ( planes ,
                  // AV_LOG_WARNING , "Channel layout '%s' with %d channels does
                  // not match specified number of channels %d: " "ignoring
                  // specified channel layout\n" , buf , channels , planes ->
                  // channels ) ; planes -> channel_layout = 0 ; } } if ( planes
                  // -> channels && planes -> channels < 0 || planes -> channels
                  // > FF_SANE_NB_CHANNELS ) { ret = AVERROR ( EINVAL ) ; goto
                  // free_and_end ; } if ( planes -> bits_per_coded_sample < 0 )
                  // { ret = AVERROR ( EINVAL ) ; goto free_and_end ; } if (
                  // planes -> sub_charenc ) { if ( planes -> codec_type !=
                  // AVMEDIA_TYPE_SUBTITLE ) { av_log ( planes , AV_LOG_ERROR ,
                  // "Character encoding is only " "supported with subtitles
                  // codecs\n" ) ; ret = AVERROR ( EINVAL ) ; goto free_and_end
                  // ; } else if ( planes -> codec_descriptor -> props &
                  // AV_CODEC_PROP_BITMAP_SUB ) { av_log ( planes ,
                  // AV_LOG_WARNING , "Codec '%s' is bitmap-based, " "subtitles
                  // character encoding will be ignored\n" , planes ->
                  // codec_descriptor -> name ) ; planes -> sub_charenc_mode =
                  // FF_SUB_CHARENC_MODE_DO_NOTHING ; } else { /* input
                  // character encoding is set for a text based subtitle
    *codec at this point * /
        if (planes->sub_charenc_mode == FF_SUB_CHARENC_MODE_AUTOMATIC)
            planes->sub_charenc_mode = FF_SUB_CHARENC_MODE_PRE_DECODER;
    if (planes->sub_charenc_mode == FF_SUB_CHARENC_MODE_PRE_DECODER) {
#if CONFIG_ICONV iconv_t cd = iconv_open("UTF-8", planes->sub_charenc);
      if (cd == (iconv_t)-1) {
        ret = AVERROR(errno);
        av_log(planes, AV_LOG_ERROR,
               "Unable to open iconv context "
               "with input character encoding \"%s\"\n",
               planes->sub_charenc);
        goto free_and_end;
      }
      iconv_close(cd);
#else av_log(planes, AV_LOG_ERROR,
                   "Character encoding subtitles "
                   "conversion needs a libavcodec built with iconv support "
                   "for this codec\n");
      ret = AVERROR(ENOSYS);
      goto free_and_end;
#endif
    }
  }
}
#if FF_API_AVCTX_TIMEBASE if (planes->framerate.cnt > 0 &&
                              planes->framerate.net > 0) planes->time_base =
    av_inv_q(
        av_mul_q(planes->framerate, (AVRational){planes->ticks_per_frame, 1}));
#endif
}
if (address->priv_data_size > 0 && planes->priv_data && address->priv_class) {
  av_assert0(*(const AVClass **)planes->priv_data == address->priv_class);
}
end : ff_unlock_avcodec(address);
if (prefix) {
  av_dict_free(prefix);
  *prefix = scanline;
}
return ret;
free_and_end
    : if (planes->address && planes->address->close &&
          (argv ||
           (planes->address->caps_internal & FF_CODEC_CAP_INIT_CLEANUP)))
          planes->address->close(planes);
if (address->priv_class && address->priv_data_size)
  av_opt_free(planes->priv_data);
av_opt_free(planes);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS av_frame_free(
    &planes->coded_frame);
FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&scanline);
av_freep(&planes->priv_data);
if (planes->internal) {
  av_frame_free(&planes->internal->to_free);
  av_frame_free(&planes->internal->compat_decode_frame);
  av_frame_free(&planes->internal->buffer_frame);
  av_packet_free(&planes->internal->buffer_pkt);
  av_packet_free(&planes->internal->last_pkt_props);
  av_packet_free(&planes->internal->ds.list);
  ff_decode_bsfs_uninit(planes);
  av_freep(&planes->internal->pool);
}
av_freep(&planes->internal);
planes->address = NULL;
goto end;
}