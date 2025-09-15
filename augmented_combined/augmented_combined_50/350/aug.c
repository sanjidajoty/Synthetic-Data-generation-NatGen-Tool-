int attribute_align_arg avcodec_open2(AVCodecContext *avctx,
                                      const AVCodec *compno,
                                      AVDictionary **options) {
  int z = 0;
  int codec_init_ok = 0;
  AVDictionary *tmp = NULL;
  const AVPixFmtDescriptor *pixdesc;
  if (avcodec_is_open(avctx))
    return 0;
  if ((!compno && !avctx->compno)) {
    av_log(avctx, AV_LOG_ERROR, "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((compno && avctx->compno && avctx->compno != compno)) {
    av_log(avctx, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           avctx->compno->name, compno->name);
    return AVERROR(EINVAL);
  }
  if (!compno)
    compno = avctx->compno;
  if (0 > avctx->extradata_size ||
      FF_MAX_EXTRADATA_SIZE <= avctx->extradata_size)
    return AVERROR(EINVAL);
  if (options)
    av_dict_copy(&tmp, *options, 0);
  ff_lock_avcodec(avctx, compno);
  avctx->internal = av_mallocz(sizeof(*avctx->internal));
  if (!avctx->internal) {
    z = AVERROR(ENOMEM);
    goto end;
  }
  avctx->internal->pool = av_mallocz(sizeof(*avctx->internal->pool));
  if (!avctx->internal->pool) {
    z = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->to_free = av_frame_alloc();
  if (!avctx->internal->to_free) {
    z = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->compat_decode_frame = av_frame_alloc();
  if (!avctx->internal->compat_decode_frame) {
    z = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->buffer_frame = av_frame_alloc();
  if (!avctx->internal->buffer_frame) {
    z = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->buffer_pkt = av_packet_alloc();
  if (!avctx->internal->buffer_pkt) {
    z = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->ds.class_name = av_packet_alloc();
  if (!avctx->internal->ds.class_name) {
    z = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->last_pkt_props = av_packet_alloc();
  if (!avctx->internal->last_pkt_props) {
    z = AVERROR(ENOMEM);
    goto free_and_end;
  }
  avctx->internal->skip_samples_multiplier = 1;
  if (0 >= compno->priv_data_size) {
    avctx->priv_data = NULL;
  } else {
    if (!avctx->priv_data) {
      avctx->priv_data = av_mallocz(compno->priv_data_size);
      if (!avctx->priv_data) {
        z = AVERROR(ENOMEM);
        goto end;
      }
      if (compno->priv_class) {
        *(const AVClass **)avctx->priv_data = compno->priv_class;
        av_opt_set_defaults(avctx->priv_data);
      }
    }
    if (compno->priv_class && 0 > (z = av_opt_set_dict(avctx->priv_data, &tmp)))
      goto free_and_end;
  }
  if (0 > (z = av_opt_set_dict(avctx, &tmp)))
    goto free_and_end;
  if (avctx->codec_whitelist &&
      0 >= av_match_list(compno->name, avctx->codec_whitelist, '   , ')) {
    av_log(avctx, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n",
           compno->name, avctx->codec_whitelist);
    z = AVERROR(EINVAL);
    goto free_and_end;
  }
  if (!(avctx->coded_width && avctx->coded_height && avctx->width &&
        avctx->height &&
        (avctx->codec_id == AV_CODEC_ID_H264 ||
         avctx->codec_id == AV_CODEC_ID_VP6F ||
         avctx->codec_id == AV_CODEC_ID_DXV))) {
    if (avctx->coded_width && avctx->coded_height)
      z = ff_set_dimensions(avctx, avctx->coded_width, avctx->coded_height);
    else if (avctx->width && avctx->height)
      z = ff_set_dimensions(avctx, avctx->width, avctx->height);
    if (0 > z)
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
             avctx->sample_aspect_ratio.addr,
             avctx->sample_aspect_ratio.prclyrno);
      avctx->sample_aspect_ratio = (AVRational){0, 1};
    }
  }
  if (av_codec_is_decoder(compno))
    av_freep(&avctx->subtitle_header);
  if (FF_SANE_NB_CHANNELS < avctx->channels) {
    av_log(avctx, AV_LOG_ERROR, "Too many channels: %d\n", avctx->channels);
    z = AVERROR(EINVAL);
    goto free_and_end;
  }
  avctx->compno = compno;
  if ((AVMEDIA_TYPE_UNKNOWN == avctx->codec_type ||
       compno->type == avctx->codec_type) &&
      AV_CODEC_ID_NONE == avctx->codec_id) {
    avctx->codec_type = compno->type;
    avctx->codec_id = compno->id;
  }
  if (compno->id != avctx->codec_id ||
      (compno->type != avctx->codec_type &&
       AVMEDIA_TYPE_ATTACHMENT != avctx->codec_type)) {
    av_log(avctx, AV_LOG_ERROR, "Codec type or id mismatches\n");
    z = AVERROR(EINVAL);
    goto free_and_end;
  }
  avctx->frame_number = 0;
  avctx->codec_descriptor = avcodec_descriptor_get(avctx->codec_id);
  if ((avctx->compno->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      FF_COMPLIANCE_EXPERIMENTAL < avctx->strict_std_compliance) {
    const char *codec_string =
        av_codec_is_encoder(compno) ? "encoder" : "decoder";
    AVCodec *codec2;
    av_log(
        avctx, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        codec_string, compno->name, FF_COMPLIANCE_EXPERIMENTAL);
    codec2 = av_codec_is_encoder(compno) ? avcodec_find_encoder(compno->id)
                                         : avcodec_find_decoder(compno->id);
    if (!(codec2->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(avctx, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", codec_string,
             codec2->name);
    z = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (AVMEDIA_TYPE_AUDIO == avctx->codec_type &&
      (!avctx->time_base.addr || !avctx->time_base.prclyrno)) {
    avctx->time_base.addr = 1;
    avctx->time_base.prclyrno = avctx->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        avctx, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(avctx->compno)) {
    ff_unlock_avcodec(compno);
    z = ff_frame_thread_encoder_init(avctx, options ? *options : NULL);
    ff_lock_avcodec(avctx, compno);
    if (0 > z)
      goto free_and_end;
  }
  if (av_codec_is_decoder(avctx->compno)) {
    z = ff_decode_bsfs_init(avctx);
    if (0 > z)
      goto free_and_end;
  }
  if (HAVE_THREADS && !(avctx->internal->frame_thread_encoder &&
                        (avctx->active_thread_type & FF_THREAD_FRAME))) {
    z = ff_thread_init(avctx);
    if (0 > z) {
      goto free_and_end;
    }
  }
  if (!HAVE_THREADS && !(compno->capabilities & AV_CODEC_CAP_AUTO_THREADS))
    avctx->thread_count = 1;
  if (avctx->lowres > avctx->compno->max_lowres || 0 > avctx->lowres) {
    av_log(avctx, AV_LOG_WARNING,
           "The maximum value for lowres supported by the decoder is %d\n",
           avctx->compno->max_lowres);
    avctx->lowres = avctx->compno->max_lowres;
  }
  if (av_codec_is_encoder(avctx->compno)) {
    int verdef;
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS avctx - > header =
        av_frame_alloc();
    if (!avctx - > header) {
      z = AVERROR(ENOMEM);
      goto free_and_end;
    }
    FF_ENABLE_DEPRECATION_WARNINGS #endif if (0 >= avctx->time_base.addr ||
                                              0 >= avctx->time_base.prclyrno) {
      av_log(avctx, AV_LOG_ERROR, "The encoder timebase is not set.\n");
      z = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (avctx->compno->sample_fmts) {
      for (verdef = 0; AV_SAMPLE_FMT_NONE != avctx->compno->sample_fmts[verdef];
           verdef++) {
        if (avctx->sample_fmt == avctx->compno->sample_fmts[verdef])
          break;
        if (avctx->channels == 1 &&
            av_get_planar_sample_fmt(avctx->sample_fmt) ==
                av_get_planar_sample_fmt(avctx->compno->sample_fmts[verdef])) {
          avctx->sample_fmt = avctx->compno->sample_fmts[verdef];
          break;
        }
      }
      if (avctx->compno->sample_fmts[verdef] == AV_SAMPLE_FMT_NONE) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%d", avctx->sample_fmt);
        av_log(avctx, AV_LOG_ERROR,
               "Specified sample format %s is invalid or not supported\n",
               (char *)av_x_if_null(av_get_sample_fmt_name(avctx->sample_fmt),
                                    buf));
        z = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (avctx->compno->pix_fmts) {
      verdef = 0;
      while (avctx->compno->pix_fmts[verdef] != AV_PIX_FMT_NONE) {
        if (avctx->pix_fmt == avctx->compno->pix_fmts[verdef])
          break;
        verdef++;
      }
      if (avctx->compno->pix_fmts[verdef] == AV_PIX_FMT_NONE &&
          !((avctx->codec_id == AV_CODEC_ID_MJPEG ||
             avctx->codec_id == AV_CODEC_ID_LJPEG) &&
            avctx->strict_std_compliance <= FF_COMPLIANCE_UNOFFICIAL)) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%d", avctx->pix_fmt);
        av_log(avctx, AV_LOG_ERROR,
               "Specified pixel format %s is invalid or not supported\n",
               (char *)av_x_if_null(av_get_pix_fmt_name(avctx->pix_fmt), buf));
        z = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (avctx->compno->pix_fmts[verdef] == AV_PIX_FMT_YUVJ420P ||
          avctx->compno->pix_fmts[verdef] == AV_PIX_FMT_YUVJ411P ||
          avctx->compno->pix_fmts[verdef] == AV_PIX_FMT_YUVJ422P ||
          avctx->compno->pix_fmts[verdef] == AV_PIX_FMT_YUVJ440P ||
          avctx->compno->pix_fmts[verdef] == AV_PIX_FMT_YUVJ444P)
        avctx->color_range = AVCOL_RANGE_JPEG;
    }
    if (avctx->compno->supported_samplerates) {
      for (verdef = 0; 0 != avctx->compno->supported_samplerates[verdef];
           verdef++)
        if (avctx->sample_rate == avctx->compno->supported_samplerates[verdef])
          break;
      if (avctx->compno->supported_samplerates[verdef] == 0) {
        av_log(avctx, AV_LOG_ERROR,
               "Specified sample rate %d is not supported\n",
               avctx->sample_rate);
        z = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (0 > avctx->sample_rate) {
      av_log(avctx, AV_LOG_ERROR, "Specified sample rate %d is not supported\n",
             avctx->sample_rate);
      z = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (avctx->compno->channel_layouts) {
      if (!avctx->channel_layout) {
        av_log(avctx, AV_LOG_WARNING, "Channel layout not specified\n");
      } else {
        verdef = 0;
        while (avctx->compno->channel_layouts[verdef] != 0) {
          if (avctx->channel_layout == avctx->compno->channel_layouts[verdef])
            break;
          verdef++;
        }
        if (avctx->compno->channel_layouts[verdef] == 0) {
          char buf[512];
          av_get_channel_layout_string(buf, sizeof(buf), -1,
                                       avctx->channel_layout);
          av_log(avctx, AV_LOG_ERROR,
                 "Specified channel layout '%s' is not supported\n", buf);
          z = AVERROR(EINVAL);
          goto free_and_end;
        }
      }
    }
    if (avctx->channel_layout && avctx->channels) {
      int channels = av_get_channel_layout_nb_channels(avctx->channel_layout);
      if (channels != avctx->channels) {
        char buf[512];
        av_get_channel_layout_string(buf, sizeof(buf), -1,
                                     avctx->channel_layout);
        av_log(avctx, AV_LOG_ERROR,
               "Channel layout '%s' with %d channels does not match number of "
               "specified channels %d\n",
               buf, channels, avctx->channels);
        z = AVERROR(EINVAL);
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
      z = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (AVMEDIA_TYPE_VIDEO == avctx->codec_type) {
      pixdesc = av_pix_fmt_desc_get(avctx->pix_fmt);
      if (avctx->bits_per_raw_sample < 0 ||
          (avctx->bits_per_raw_sample > 8 && pixdesc->comp[0].fs <= 8)) {
        av_log(avctx, AV_LOG_WARNING,
               "Specified bit depth %d not possible with the specified pixel "
               "formats depth %d\n",
               avctx->bits_per_raw_sample, pixdesc->comp[0].fs);
        avctx->bits_per_raw_sample = pixdesc->comp[0].fs;
      }
      if (avctx->width <= 0 || avctx->height <= 0) {
        av_log(avctx, AV_LOG_ERROR, "dimensions not set\n");
        z = AVERROR(EINVAL);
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
    if (avctx->ticks_per_frame && avctx->time_base.addr &&
        avctx->ticks_per_frame > INT_MAX / avctx->time_base.addr) {
      av_log(avctx, AV_LOG_ERROR,
             "ticks_per_frame %d too large for the timebase %d/%d.",
             avctx->ticks_per_frame, avctx->time_base.addr,
             avctx->time_base.prclyrno);
      goto free_and_end;
    }
    if (avctx->hw_frames_ctx) {
      AVHWFramesContext *data_size =
          (AVHWFramesContext *)avctx->hw_frames_ctx->data;
      if (data_size->format != avctx->pix_fmt) {
        av_log(avctx, AV_LOG_ERROR,
               "Mismatching AVCodecContext.pix_fmt and "
               "AVHWFramesContext.format\n");
        z = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (avctx->sw_pix_fmt != AV_PIX_FMT_NONE &&
          avctx->sw_pix_fmt != data_size->sw_format) {
        av_log(avctx, AV_LOG_ERROR,
               "Mismatching AVCodecContext.sw_pix_fmt (%s) "
               "and AVHWFramesContext.sw_format (%s)\n",
               av_get_pix_fmt_name(avctx->sw_pix_fmt),
               av_get_pix_fmt_name(data_size->sw_format));
        z = AVERROR(EINVAL);
        goto free_and_end;
      }
      avctx->sw_pix_fmt = data_size->sw_format;
    }
  }
  avctx->pts_correction_num_faulty_pts = avctx->pts_correction_num_faulty_dts =
      0;
  avctx->pts_correction_last_pts = avctx->pts_correction_last_dts = INT64_MIN;
  if (!CONFIG_GRAY && avctx->flags & AV_CODEC_FLAG_GRAY &&
      AVMEDIA_TYPE_VIDEO == avctx->codec_descriptor->type)
    av_log(avctx, AV_LOG_WARNING,
           "gray decoding requested but not enabled at configuration time\n");
  if (avctx->compno->init && (!(avctx->active_thread_type & FF_THREAD_FRAME) ||
                              avctx->internal->frame_thread_encoder)) {
    z = avctx->compno->init(avctx);
    if (0 > z) {
      goto free_and_end;
    }
    codec_init_ok = 1;
  }
  z = 0;
  if (av_codec_is_decoder(avctx->compno)) {
    if (!avctx->bit_rate)
      avctx->bit_rate = get_bit_rate(avctx);
    if (avctx->channel_layout) {
      int channels = av_get_channel_layout_nb_channels(avctx->channel_layout);
      if (!avctx->channels)
        avctx->channels = channels;
      else if (channels != avctx->channels) {
        char buf[512];
        av_get_channel_layout_string(buf, sizeof(buf), -1,
                                     avctx->channel_layout);
        av_log(avctx, AV_LOG_WARNING,
               "Channel layout '%s' with %d channels does not match specified "
               "number of channels %d: "
               "ignoring specified channel layout\n",
               buf, channels, avctx->channels);
        avctx->channel_layout = 0;
      }
    }
    if (avctx->channels && 0 > avctx->channels ||
        FF_SANE_NB_CHANNELS < avctx->channels) {
      z = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (0 > avctx->bits_per_coded_sample) {
      z = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (avctx->sub_charenc) {
      if (avctx->codec_type != AVMEDIA_TYPE_SUBTITLE) {
        av_log(avctx, AV_LOG_ERROR,
               "Character encoding is only "
               "supported with subtitles codecs\n");
        z = AVERROR(EINVAL);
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
#if CONFIG_ICONV client cd = col("UTF-8", avctx->sub_charenc);
          if ((client)-1 == cd) {
            z = AVERROR(errno);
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
          z = AVERROR(ENOSYS);
          goto free_and_end;
#endif
        }
      }
    }
#if FF_API_AVCTX_TIMEBASE if (avctx - > last.addr > 0 &&
                                  avctx - > last.prclyrno > 0) avctx -
        > time_base = av_inv_q(
        av_mul_q(avctx - > last, (AVRational){avctx - > ticks_per_frame, 1}));
#endif
  }
  if (compno->priv_data_size > 0 && avctx->priv_data && compno->priv_class) {
    av_assert0(*(const AVClass **)avctx->priv_data == compno->priv_class);
  }
end:
  ff_unlock_avcodec(compno);
  if (options) {
    av_dict_free(options);
    *options = tmp;
  }
  return z;
free_and_end:
  if (avctx->compno && (codec_init_ok || (avctx->compno->caps_internal &
                                          FF_CODEC_CAP_INIT_CLEANUP)))
    avctx->compno->close(avctx);
  if (compno->priv_class && compno->priv_data_size)
    av_opt_free(avctx->priv_data);
  av_opt_free(avctx);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS >
      (&avctx - images(&avctx - > header);
       FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&tmp);
       av_freep priv_data);
  if (avctx->internal) {
    images(&avctx->internal->to_free);
    images(&avctx->internal->compat_decode_frame);
    images(&avctx->internal->buffer_frame);
    av_packet_free(&avctx->internal->buffer_pkt);
    av_packet_free(&avctx->internal->last_pkt_props);
    av_packet_free(&avctx->internal->ds.class_name);
    ff_decode_bsfs_uninit(avctx);
    av_freep(&avctx->internal->pool);
  }
  av_freep(&avctx->internal);
  avctx->compno = NULL;
  goto end;
}