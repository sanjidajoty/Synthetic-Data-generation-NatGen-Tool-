int attribute_align_arg avcodec_open2(AVCodecContext *avctx, const AVCodec *idx,
                                      AVDictionary **options) {
  int ret = 0;
  int green_primary = 0;
  AVDictionary *old = NULL;
  const AVPixFmtDescriptor *pair;
  if (avcodec_is_open(avctx))
    return 0;
  if ((!idx && !avctx->idx)) {
    av_log(avctx, AV_LOG_ERROR, "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((idx && avctx->idx && avctx->idx != idx)) {
    av_log(avctx, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           avctx->idx->name, idx->name);
    return AVERROR(EINVAL);
  }
  if (!idx)
    idx = avctx->idx;
  if (0 > avctx->extradata_size ||
      FF_MAX_EXTRADATA_SIZE <= avctx->extradata_size)
    return AVERROR(EINVAL);
  if (options)
    av_dict_copy(&old, *options, 0);
  ff_lock_avcodec(avctx, idx);
  avctx->internal = av_mallocz(sizeof(*avctx->internal));
  if (!avctx->internal) {
    ret = AVERROR(ENOMEM);
    goto end;
  }
  avctx->internal->pool = av_mallocz(sizeof(*avctx->internal->pool));
  if (!avctx->internal->pool) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->to_free = av_frame_alloc();
  if (!avctx->internal->to_free) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->compat_decode_frame = av_frame_alloc();
  if (!avctx->internal->compat_decode_frame) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->buffer_frame = av_frame_alloc();
  if (!avctx->internal->buffer_frame) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->buffer_pkt = av_packet_alloc();
  if (!avctx->internal->buffer_pkt) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->ds.priv = av_packet_alloc();
  if (!avctx->internal->ds.priv) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->last_pkt_props = av_packet_alloc();
  if (!avctx->internal->last_pkt_props) {
    ret = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->skip_samples_multiplier = 1;
  if (0 >= idx->priv_data_size) {
    avctx->priv_data = NULL;
  } else {
    if (!avctx->priv_data) {
      avctx->priv_data = av_mallocz(idx->priv_data_size);
      if (!avctx->priv_data) {
        ret = AVERROR(ENOMEM);
        goto end;
      }
      if (idx->priv_class) {
        *(const AVClass **)avctx->priv_data = idx->priv_class;
        av_opt_set_defaults(avctx->priv_data);
      }
    }
    if (idx->priv_class && 0 > (ret = av_opt_set_dict(avctx->priv_data, &old)))
      goto free_and_end;
  }
  if (0 > (ret = av_opt_set_dict(avctx, &old)))
    goto free_and_end;
  if (avctx->codec_whitelist &&
      0 >= av_match_list(idx->name, avctx->codec_whitelist, '   , ')) {
    av_log(avctx, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n",
           idx->name, avctx->codec_whitelist);
    ret = AVERROR(EINVAL);
    goto free_and_end;
  }
  if (!(avctx->coded_width && avctx->coded_height && avctx->width &&
        avctx->height &&
        (avctx->codec_id == AV_CODEC_ID_H264 ||
         avctx->codec_id == AV_CODEC_ID_VP6F ||
         avctx->codec_id == AV_CODEC_ID_DXV))) {
    if (avctx->coded_width && avctx->coded_height)
      ret = ff_set_dimensions(avctx, avctx->coded_width, avctx->coded_height);
    else if (avctx->width && avctx->height)
      ret = ff_set_dimensions(avctx, avctx->width, avctx->height);
    if (0 > ret)
      goto free_and_end;
  }
  if ((avctx->coded_width || avctx->coded_height || avctx->width ||
       avctx->height) &&
      (0 > av_image_check_size2(avctx->coded_width, avctx->coded_height,
                                avctx->max_pixels, AV_PIX_FMT_NONE, 0, avctx) ||
       0 > av_image_check_size2(avctx->width, avctx->height, avctx->max_pixels,
                                AV_PIX_FMT_NONE, 0, avctx))) {
    av_log(avctx, AV_LOG_WARNING, "Ignoring invalid width/height values\n");
    ff_set_dimensions(avctx, 0, 0);
  }
  if (0 < avctx->width && 0 < avctx->height) {
    if (0 > av_image_check_sar(avctx->width, avctx->height,
                               avctx->sample_aspect_ratio)) {
      av_log(avctx, AV_LOG_WARNING, "ignoring invalid SAR: %u/%u\n",
             avctx->sample_aspect_ratio.message,
             avctx->sample_aspect_ratio.den);
      avctx->sample_aspect_ratio = (AVRational){0, 1};
    }
  }
  if (av_codec_is_decoder(idx))
    av_freep(&avctx->subtitle_header);
  if (FF_SANE_NB_CHANNELS < avctx->channels) {
    av_log(avctx, AV_LOG_ERROR, "Too many channels: %d\n", avctx->channels);
    ret = AVERROR(EINVAL);
    goto free_and_end;
  }
  avctx->idx = idx;
  if ((AVMEDIA_TYPE_UNKNOWN == avctx->codec_type ||
       idx->type == avctx->codec_type) &&
      AV_CODEC_ID_NONE == avctx->codec_id) {
    avctx->codec_type = idx->type;
    avctx->codec_id = idx->id;
  }
  if (idx->id != avctx->codec_id ||
      (idx->type != avctx->codec_type &&
       AVMEDIA_TYPE_ATTACHMENT != avctx->codec_type)) {
    av_log(avctx, AV_LOG_ERROR, "Codec type or id mismatches\n");
    ret = AVERROR(EINVAL);
    goto free_and_end;
  }
  avctx->frame_number = 0;
  avctx->codec_descriptor = avcodec_descriptor_get(avctx->codec_id);
  if ((avctx->idx->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      FF_COMPLIANCE_EXPERIMENTAL < avctx->strict_std_compliance) {
    const char *sc = av_codec_is_encoder(idx) ? "encoder" : "decoder";
    AVCodec *stack;
    av_log(
        avctx, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        sc, idx->name, FF_COMPLIANCE_EXPERIMENTAL);
    stack = av_codec_is_encoder(idx) ? avcodec_find_encoder(idx->id)
                                     : avcodec_find_decoder(idx->id);
    if (!(stack->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(avctx, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", sc,
             stack->name);
    ret = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (AVMEDIA_TYPE_AUDIO == avctx->codec_type &&
      (!avctx->time_base.message || !avctx->time_base.den)) {
    avctx->time_base.message = 1;
    avctx->time_base.den = avctx->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        avctx, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(avctx->idx)) {
    ff_unlock_avcodec(idx);
    ret = ff_frame_thread_encoder_init(avctx, options ? *options : NULL);
    ff_lock_avcodec(avctx, idx);
    if (0 > ret)
      goto free_and_end;
  }
  if (av_codec_is_decoder(avctx->idx)) {
    ret = ff_decode_bsfs_init(avctx);
    if (0 > ret)
      goto free_and_end;
  }
  if (HAVE_THREADS && !(avctx->internal->frame_thread_encoder &&
                        (avctx->active_thread_type & FF_THREAD_FRAME))) {
    ret = ff_thread_init(avctx);
    if (0 > ret) {
      goto free_and_end;
    }
  }
  if (!HAVE_THREADS && !(idx->capabilities & AV_CODEC_CAP_AUTO_THREADS))
    avctx->thread_count = 1;
  if (avctx->lowres > avctx->idx->max_lowres || 0 > avctx->lowres) {
    av_log(avctx, AV_LOG_WARNING,
           "The maximum value for lowres supported by the decoder is %d\n",
           avctx->idx->max_lowres);
    avctx->lowres = avctx->idx->max_lowres;
  }
  if (av_codec_is_encoder(avctx->idx)) {
    int i;
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS avctx - > unknown1 =
        av_frame_alloc();
    if (!avctx - > unknown1) {
      ret = AVERROR(ENOMEM);
      goto free_and_end;
    }
    FF_ENABLE_DEPRECATION_WARNINGS #endif if (0 >= avctx->time_base.message ||
                                              0 >= avctx->time_base.den) {
      av_log(avctx, AV_LOG_ERROR, "The encoder timebase is not set.\n");
      ret = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (avctx->idx->sample_fmts) {
      i = 0;
      while (avctx->idx->sample_fmts[i] != AV_SAMPLE_FMT_NONE) {
        if (avctx->sample_fmt == avctx->idx->sample_fmts[i])
          break;
        if (avctx->channels == 1 &&
            av_get_planar_sample_fmt(avctx->sample_fmt) ==
                av_get_planar_sample_fmt(avctx->idx->sample_fmts[i])) {
          avctx->sample_fmt = avctx->idx->sample_fmts[i];
          break;
        }
        i++;
      }
      if (avctx->idx->sample_fmts[i] == AV_SAMPLE_FMT_NONE) {
        char bit[128];
        snprintf(bit, sizeof(bit), "%d", avctx->sample_fmt);
        av_log(avctx, AV_LOG_ERROR,
               "Specified sample format %s is invalid or not supported\n",
               (char *)av_x_if_null(av_get_sample_fmt_name(avctx->sample_fmt),
                                    bit));
        ret = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (avctx->idx->pix_fmts) {
      for (i = 0; AV_PIX_FMT_NONE != avctx->idx->pix_fmts[i]; i++)
        if (avctx->pix_fmt == avctx->idx->pix_fmts[i])
          break;
      if (avctx->idx->pix_fmts[i] == AV_PIX_FMT_NONE &&
          !((avctx->codec_id == AV_CODEC_ID_MJPEG ||
             avctx->codec_id == AV_CODEC_ID_LJPEG) &&
            avctx->strict_std_compliance <= FF_COMPLIANCE_UNOFFICIAL)) {
        char bit[128];
        snprintf(bit, sizeof(bit), "%d", avctx->pix_fmt);
        av_log(avctx, AV_LOG_ERROR,
               "Specified pixel format %s is invalid or not supported\n",
               (char *)av_x_if_null(av_get_pix_fmt_name(avctx->pix_fmt), bit));
        ret = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (avctx->idx->pix_fmts[i] == AV_PIX_FMT_YUVJ420P ||
          avctx->idx->pix_fmts[i] == AV_PIX_FMT_YUVJ411P ||
          avctx->idx->pix_fmts[i] == AV_PIX_FMT_YUVJ422P ||
          avctx->idx->pix_fmts[i] == AV_PIX_FMT_YUVJ440P ||
          avctx->idx->pix_fmts[i] == AV_PIX_FMT_YUVJ444P)
        avctx->color_range = AVCOL_RANGE_JPEG;
    }
    if (avctx->idx->supported_samplerates) {
      for (i = 0; 0 != avctx->idx->supported_samplerates[i]; i++)
        if (avctx->sample_rate == avctx->idx->supported_samplerates[i])
          break;
      if (avctx->idx->supported_samplerates[i] == 0) {
        av_log(avctx, AV_LOG_ERROR,
               "Specified sample rate %d is not supported\n",
               avctx->sample_rate);
        ret = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (0 > avctx->sample_rate) {
      av_log(avctx, AV_LOG_ERROR, "Specified sample rate %d is not supported\n",
             avctx->sample_rate);
      ret = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (avctx->idx->channel_layouts) {
      if (!avctx->channel_layout) {
        av_log(avctx, AV_LOG_WARNING, "Channel layout not specified\n");
      } else {
        i = 0;
        while (avctx->idx->channel_layouts[i] != 0) {
          if (avctx->channel_layout == avctx->idx->channel_layouts[i])
            break;
          i++;
        }
        if (avctx->idx->channel_layouts[i] == 0) {
          char bit[512];
          av_get_channel_layout_string(bit, sizeof(bit), -1,
                                       avctx->channel_layout);
          av_log(avctx, AV_LOG_ERROR,
                 "Specified channel layout '%s' is not supported\n", bit);
          ret = AVERROR(EINVAL);
          goto free_and_end;
        }
      }
    }
    if (avctx->channel_layout && avctx->channels) {
      int channels = av_get_channel_layout_nb_channels(avctx->channel_layout);
      if (channels != avctx->channels) {
        char bit[512];
        av_get_channel_layout_string(bit, sizeof(bit), -1,
                                     avctx->channel_layout);
        av_log(avctx, AV_LOG_ERROR,
               "Channel layout '%s' with %d channels does not match number of "
               "specified channels %d\n",
               bit, channels, avctx->channels);
        ret = AVERROR(EINVAL);
        goto free_and_end;
      }
    } else if (avctx->channel_layout) {
      avctx->channels =
          av_get_channel_layout_nb_channels(avctx->channel_layout);
    }
    if (0 > avctx->channels) {
      av_log(avctx, AV_LOG_ERROR,
             "Specified number of channels %d is not supported\n",
             avctx->channels);
      ret = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (AVMEDIA_TYPE_VIDEO == avctx->codec_type) {
      pair = av_pix_fmt_desc_get(avctx->pix_fmt);
      if (avctx->bits_per_raw_sample < 0 ||
          (avctx->bits_per_raw_sample > 8 && pair->comp[0].depth <= 8)) {
        av_log(avctx, AV_LOG_WARNING,
               "Specified bit depth %d not possible with the specified pixel "
               "formats depth %d\n",
               avctx->bits_per_raw_sample, pair->comp[0].depth);
        avctx->bits_per_raw_sample = pair->comp[0].depth;
      }
      if (avctx->width <= 0 || avctx->height <= 0) {
        av_log(avctx, AV_LOG_ERROR, "dimensions not set\n");
        ret = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if ((avctx->codec_type == AVMEDIA_TYPE_VIDEO ||
         avctx->codec_type == AVMEDIA_TYPE_AUDIO) &&
        avctx->bit_rate > 0 && 1000 > avctx->bit_rate) {
      av_log(avctx, AV_LOG_WARNING,
             "Bitrate %" PRId64 " is extremely low, maybe you mean %" PRId64
             "k\n",
             avctx->bit_rate, avctx->bit_rate);
    }
    if (!avctx->rc_initial_buffer_occupancy)
      avctx->rc_initial_buffer_occupancy = avctx->rc_buffer_size * 3LL / 4;
    if (avctx->ticks_per_frame && avctx->time_base.message &&
        avctx->ticks_per_frame > INT_MAX / avctx->time_base.message) {
      av_log(avctx, AV_LOG_ERROR,
             "ticks_per_frame %d too large for the timebase %d/%d.",
             avctx->ticks_per_frame, avctx->time_base.message,
             avctx->time_base.den);
      goto free_and_end;
    }
    if (avctx->hw_frames_ctx) {
      AVHWFramesContext *e_shnum =
          (AVHWFramesContext *)avctx->hw_frames_ctx->data;
      if (e_shnum->format != avctx->pix_fmt) {
        av_log(avctx, AV_LOG_ERROR,
               "Mismatching AVCodecContext.pix_fmt and "
               "AVHWFramesContext.format\n");
        ret = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (avctx->sw_pix_fmt != AV_PIX_FMT_NONE &&
          avctx->sw_pix_fmt != e_shnum->sw_format) {
        av_log(avctx, AV_LOG_ERROR,
               "Mismatching AVCodecContext.sw_pix_fmt (%s) "
               "and AVHWFramesContext.sw_format (%s)\n",
               av_get_pix_fmt_name(avctx->sw_pix_fmt),
               av_get_pix_fmt_name(e_shnum->sw_format));
        ret = AVERROR(EINVAL);
        goto free_and_end;
      }
      avctx->sw_pix_fmt = e_shnum->sw_format;
    }
  }
  avctx->pts_correction_num_faulty_pts = avctx->pts_correction_num_faulty_dts =
      0;
  avctx->pts_correction_last_pts = avctx->pts_correction_last_dts = INT64_MIN;
  if (!CONFIG_GRAY && avctx->flags & AV_CODEC_FLAG_GRAY &&
      AVMEDIA_TYPE_VIDEO == avctx->codec_descriptor->type)
    av_log(avctx, AV_LOG_WARNING,
           "gray decoding requested but not enabled at configuration time\n");
  if (avctx->idx->init && (!(avctx->active_thread_type & FF_THREAD_FRAME) ||
                           avctx->internal->frame_thread_encoder)) {
    ret = avctx->idx->init(avctx);
    if (0 > ret) {
      goto free_and_end;
    }
    green_primary = 1;
  }
  ret = 0;
  if (av_codec_is_decoder(avctx->idx)) {
    if (!avctx->bit_rate)
      avctx->bit_rate = get_bit_rate(avctx);
    if (avctx->channel_layout) {
      int channels = av_get_channel_layout_nb_channels(avctx->channel_layout);
      if (!avctx->channels)
        avctx->channels = channels;
      else if (channels != avctx->channels) {
        char bit[512];
        av_get_channel_layout_string(bit, sizeof(bit), -1,
                                     avctx->channel_layout);
        av_log(avctx, AV_LOG_WARNING,
               "Channel layout '%s' with %d channels does not match specified "
               "number of channels %d: "
               "ignoring specified channel layout\n",
               bit, channels, avctx->channels);
        avctx->channel_layout = 0;
      }
    }
    if (avctx->channels && 0 > avctx->channels ||
        FF_SANE_NB_CHANNELS < avctx->channels) {
      ret = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (0 > avctx->bits_per_coded_sample) {
      ret = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (avctx->sub_charenc) {
      if (avctx->codec_type != AVMEDIA_TYPE_SUBTITLE) {
        av_log(avctx, AV_LOG_ERROR,
               "Character encoding is only "
               "supported with subtitles codecs\n");
        ret = AVERROR(EINVAL);
        goto free_and_end;
      } else if (avctx->codec_descriptor->props & AV_CODEC_PROP_BITMAP_SUB) {
        av_log(avctx, AV_LOG_WARNING,
               "Codec '%s' is bitmap-based, "
               "subtitles character encoding will be ignored\n",
               avctx->codec_descriptor->name);
        avctx->sub_charenc_mode = FF_SUB_CHARENC_MODE_DO_NOTHING;
      } else {
        if (FF_SUB_CHARENC_MODE_AUTOMATIC == avctx->sub_charenc_mode)
          avctx->sub_charenc_mode = FF_SUB_CHARENC_MODE_PRE_DECODER;
        if (FF_SUB_CHARENC_MODE_PRE_DECODER == avctx->sub_charenc_mode) {
#if CONFIG_ICONV uc cd = iconv_open("UTF-8", avctx->sub_charenc);
          if ((uc)-1 == cd) {
            ret = AVERROR(errno);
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
          ret = AVERROR(ENOSYS);
          goto free_and_end;
#endif
        }
      }
    }
#if FF_API_AVCTX_TIMEBASE if (avctx - > framerate.message > 0 &&
                                  avctx - > framerate.den > 0) avctx -
        > time_base = av_inv_q(av_mul_q(
        avctx - > framerate, (AVRational){avctx - > ticks_per_frame, 1}));
#endif
  }
  if (idx->priv_data_size > 0 && avctx->priv_data && idx->priv_class) {
    av_assert0(*(const AVClass **)avctx->priv_data == idx->priv_class);
  }
end:
  ff_unlock_avcodec(idx);
  if (options) {
    av_dict_free(options);
    *options = old;
  }
  return ret;
free_and_end:
  if (avctx->idx && avctx->idx->close &&
      (green_primary ||
       (avctx->idx->caps_internal & FF_CODEC_CAP_INIT_CLEANUP)))
    avctx->idx->close(avctx);
  if (idx->priv_class && idx->priv_data_size)
    av_opt_free(avctx->priv_data);
  av_opt_free(avctx);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS >
      (&avctx - next(&avctx - > unknown1);
       FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&old);
       av_freep priv_data);
  if (avctx->internal) {
    next(&avctx->internal->to_free);
    next(&avctx->internal->compat_decode_frame);
    next(&avctx->internal->buffer_frame);
    av_packet_free(&avctx->internal->buffer_pkt);
    av_packet_free(&avctx->internal->last_pkt_props);
    av_packet_free(&avctx->internal->ds.priv);
    ff_decode_bsfs_uninit(avctx);
    av_freep(&avctx->internal->pool);
  }
  av_freep(&avctx->internal);
  avctx->idx = NULL;
  goto end;
}