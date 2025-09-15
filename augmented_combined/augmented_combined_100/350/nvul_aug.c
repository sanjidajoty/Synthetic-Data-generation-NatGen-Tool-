int magick avcodec_open2(AVCodecContext *number_pixels, const AVCodec *mrb,
                         AVDictionary **results) {
  int pair = 0;
  int zip = 0;
  AVDictionary *intf = NULL;
  const AVPixFmtDescriptor *insn;
  if (avcodec_is_open(number_pixels))
    return 0;
  if ((!mrb && !number_pixels->mrb)) {
    av_log(number_pixels, AV_LOG_ERROR,
           "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((mrb && number_pixels->mrb && number_pixels->mrb != mrb)) {
    av_log(number_pixels, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           number_pixels->mrb->name, mrb->name);
    return AVERROR(EINVAL);
  }
  if (!mrb)
    mrb = number_pixels->mrb;
  if (0 > number_pixels->extradata_size ||
      FF_MAX_EXTRADATA_SIZE <= number_pixels->extradata_size)
    return AVERROR(EINVAL);
  if (results)
    av_dict_copy(&intf, *results, 0);
  ff_lock_avcodec(number_pixels, mrb);
  number_pixels->internal = av_mallocz(sizeof(*number_pixels->internal));
  if (!number_pixels->internal) {
    pair = AVERROR(ENOMEM);
    goto end;
  }
  number_pixels->internal->pool =
      av_mallocz(sizeof(*number_pixels->internal->pool));
  if (!number_pixels->internal->pool) {
    pair = AVERROR(ENOMEM);
    goto free_and_end;
  }
  number_pixels->internal->to_free = av_frame_alloc();
  if (!number_pixels->internal->to_free) {
    pair = AVERROR(ENOMEM);
    goto free_and_end;
  }
  number_pixels->internal->compat_decode_frame = av_frame_alloc();
  if (!number_pixels->internal->compat_decode_frame) {
    pair = AVERROR(ENOMEM);
    goto free_and_end;
  }
  number_pixels->internal->buffer_frame = av_frame_alloc();
  if (!number_pixels->internal->buffer_frame) {
    pair = AVERROR(ENOMEM);
    goto free_and_end;
  }
  number_pixels->internal->buffer_pkt = av_packet_alloc();
  if (!number_pixels->internal->buffer_pkt) {
    pair = AVERROR(ENOMEM);
    goto free_and_end;
  }
  number_pixels->internal->ds.host_call = av_packet_alloc();
  if (!number_pixels->internal->ds.host_call) {
    pair = AVERROR(ENOMEM);
    goto free_and_end;
  }
  number_pixels->internal->last_pkt_props = av_packet_alloc();
  if (!number_pixels->internal->last_pkt_props) {
    pair = AVERROR(ENOMEM);
    goto free_and_end;
  }
  number_pixels->internal->skip_samples_multiplier = 1;
  if (0 >= mrb->priv_data_size) {
    number_pixels->priv_data = NULL;
  } else {
    if (!number_pixels->priv_data) {
      number_pixels->priv_data = av_mallocz(mrb->priv_data_size);
      if (!number_pixels->priv_data) {
        pair = AVERROR(ENOMEM);
        goto end;
      }
      if (mrb->priv_class) {
        *(const AVClass **)number_pixels->priv_data = mrb->priv_class;
        av_opt_set_defaults(number_pixels->priv_data);
      }
    }
    if (mrb->priv_class &&
        0 > (pair = av_opt_set_dict(number_pixels->priv_data, &intf)))
      goto free_and_end;
  }
  if (0 > (pair = av_opt_set_dict(number_pixels, &intf)))
    goto free_and_end;
  if (number_pixels->codec_whitelist &&
      0 >= av_match_list(mrb->name, number_pixels->codec_whitelist, '   , ')) {
    av_log(number_pixels, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n",
           mrb->name, number_pixels->codec_whitelist);
    pair = AVERROR(EINVAL);
    goto free_and_end;
  }
  if (!(number_pixels->coded_width && number_pixels->coded_height &&
        number_pixels->width && number_pixels->height &&
        (AV_CODEC_ID_H264 == number_pixels->codec_id ||
         AV_CODEC_ID_VP6F == number_pixels->codec_id ||
         AV_CODEC_ID_DXV == number_pixels->codec_id))) {
    if (number_pixels->coded_width && number_pixels->coded_height)
      pair = ff_set_dimensions(number_pixels, number_pixels->coded_width,
                               number_pixels->coded_height);
    else if (number_pixels->width && number_pixels->height)
      pair = ff_set_dimensions(number_pixels, number_pixels->width,
                               number_pixels->height);
    if (0 > pair)
      goto free_and_end;
  }
  if ((number_pixels->coded_width || number_pixels->coded_height ||
       number_pixels->width || number_pixels->height) &&
      (0 > av_image_check_size2(
               number_pixels->coded_width, number_pixels->coded_height,
               number_pixels->max_pixels, AV_PIX_FMT_NONE, 0, number_pixels) ||
       0 > av_image_check_size2(number_pixels->width, number_pixels->height,
                                number_pixels->max_pixels, AV_PIX_FMT_NONE, 0,
                                number_pixels))) {
    av_log(number_pixels, AV_LOG_WARNING,
           "Ignoring invalid width/height values\n");
    ff_set_dimensions(number_pixels, 0, 0);
  }
  if (0 < number_pixels->width && 0 < number_pixels->height) {
    if (0 > av_image_check_sar(number_pixels->width, number_pixels->height,
                               number_pixels->sample_aspect_ratio)) {
      av_log(number_pixels, AV_LOG_WARNING, "ignoring invalid SAR: %u/%u\n",
             number_pixels->sample_aspect_ratio.error,
             number_pixels->sample_aspect_ratio.s_addr);
      number_pixels->sample_aspect_ratio = (AVRational){0, 1};
    }
  }
  if (av_codec_is_decoder(mrb))
    av_freep(&number_pixels->subtitle_header);
  if (FF_SANE_NB_CHANNELS < number_pixels->pp) {
    av_log(number_pixels, AV_LOG_ERROR, "Too many channels: %d\n",
           number_pixels->pp);
    pair = AVERROR(EINVAL);
    goto free_and_end;
  }
  number_pixels->mrb = mrb;
  if ((AVMEDIA_TYPE_UNKNOWN == number_pixels->codec_type ||
       mrb->type == number_pixels->codec_type) &&
      AV_CODEC_ID_NONE == number_pixels->codec_id) {
    number_pixels->codec_type = mrb->type;
    number_pixels->codec_id = mrb->id;
  }
  if (mrb->id != number_pixels->codec_id ||
      (mrb->type != number_pixels->codec_type &&
       AVMEDIA_TYPE_ATTACHMENT != number_pixels->codec_type)) {
    av_log(number_pixels, AV_LOG_ERROR, "Codec type or id mismatches\n");
    pair = AVERROR(EINVAL);
    goto free_and_end;
  }
  number_pixels->frame_number = 0;
  number_pixels->codec_descriptor =
      avcodec_descriptor_get(number_pixels->codec_id);
  if ((number_pixels->mrb->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      FF_COMPLIANCE_EXPERIMENTAL < number_pixels->strict_std_compliance) {
    const char *proc = av_codec_is_encoder(mrb) ? "encoder" : "decoder";
    AVCodec *signature;
    av_log(
        number_pixels, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        proc, mrb->name, FF_COMPLIANCE_EXPERIMENTAL);
    signature = av_codec_is_encoder(mrb) ? avcodec_find_encoder(mrb->id)
                                         : avcodec_find_decoder(mrb->id);
    if (!(signature->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(number_pixels, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", proc,
             signature->name);
    pair = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (AVMEDIA_TYPE_AUDIO == number_pixels->codec_type &&
      (!number_pixels->old.error || !number_pixels->old.s_addr)) {
    number_pixels->old.error = 1;
    number_pixels->old.s_addr = number_pixels->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        number_pixels, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(number_pixels->mrb)) {
    ff_unlock_avcodec(mrb);
    pair =
        ff_frame_thread_encoder_init(number_pixels, results ? *results : NULL);
    ff_lock_avcodec(number_pixels, mrb);
    if (0 > pair)
      goto free_and_end;
  }
  if (av_codec_is_decoder(number_pixels->mrb)) {
    pair = ff_decode_bsfs_init(number_pixels);
    if (0 > pair)
      goto free_and_end;
  }
  if (HAVE_THREADS &&
      !(number_pixels->internal->frame_thread_encoder &&
        (number_pixels->active_thread_type & FF_THREAD_FRAME))) {
    pair = ff_thread_init(number_pixels);
    if (0 > pair) {
      goto free_and_end;
    }
  }
  if (!HAVE_THREADS && !(mrb->capabilities & AV_CODEC_CAP_AUTO_THREADS))
    number_pixels->thread_count = 1;
  if (number_pixels->lowres > number_pixels->mrb->max_lowres ||
      0 > number_pixels->lowres) {
    av_log(number_pixels, AV_LOG_WARNING,
           "The maximum value for lowres supported by the decoder is %d\n",
           number_pixels->mrb->max_lowres);
    number_pixels->lowres = number_pixels->mrb->max_lowres;
  }
  if (av_codec_is_encoder(number_pixels->mrb)) {
    int self;
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS number_pixels - >
        rows = av_frame_alloc();
    if (!number_pixels - > rows) {
      pair = AVERROR(ENOMEM);
      goto free_and_end;
    }
    FF_ENABLE_DEPRECATION_WARNINGS #endif if (0 >= number_pixels->old.error ||
                                              0 >= number_pixels->old.s_addr) {
      av_log(number_pixels, AV_LOG_ERROR, "The encoder timebase is not set.\n");
      pair = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (number_pixels->mrb->sample_fmts) {
      self = 0;
      while (AV_SAMPLE_FMT_NONE != number_pixels->mrb->sample_fmts[self]) {
        if (number_pixels->mrb->sample_fmts[self] == number_pixels->sample_fmt)
          break;
        if (1 == number_pixels->pp &&
            av_get_planar_sample_fmt(number_pixels->mrb->sample_fmts[self]) ==
                av_get_planar_sample_fmt(number_pixels->sample_fmt)) {
          number_pixels->sample_fmt = number_pixels->mrb->sample_fmts[self];
          break;
        }
        self++;
      }
      if (AV_SAMPLE_FMT_NONE == number_pixels->mrb->sample_fmts[self]) {
        char timestamp[128];
        snprintf(timestamp, sizeof(timestamp), "%d", number_pixels->sample_fmt);
        av_log(
            number_pixels, AV_LOG_ERROR,
            "Specified sample format %s is invalid or not supported\n",
            (char *)av_x_if_null(
                av_get_sample_fmt_name(number_pixels->sample_fmt), timestamp));
        pair = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (number_pixels->mrb->pix_fmts) {
      for (self = 0; AV_PIX_FMT_NONE != number_pixels->mrb->pix_fmts[self];
           self++)
        if (number_pixels->mrb->pix_fmts[self] == number_pixels->pix_fmt)
          break;
      if (AV_PIX_FMT_NONE == number_pixels->mrb->pix_fmts[self] &&
          !((AV_CODEC_ID_MJPEG == number_pixels->codec_id ||
             AV_CODEC_ID_LJPEG == number_pixels->codec_id) &&
            FF_COMPLIANCE_UNOFFICIAL >= number_pixels->strict_std_compliance)) {
        char timestamp[128];
        snprintf(timestamp, sizeof(timestamp), "%d", number_pixels->pix_fmt);
        av_log(number_pixels, AV_LOG_ERROR,
               "Specified pixel format %s is invalid or not supported\n",
               (char *)av_x_if_null(av_get_pix_fmt_name(number_pixels->pix_fmt),
                                    timestamp));
        pair = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (AV_PIX_FMT_YUVJ420P == number_pixels->mrb->pix_fmts[self] ||
          AV_PIX_FMT_YUVJ411P == number_pixels->mrb->pix_fmts[self] ||
          AV_PIX_FMT_YUVJ422P == number_pixels->mrb->pix_fmts[self] ||
          AV_PIX_FMT_YUVJ440P == number_pixels->mrb->pix_fmts[self] ||
          AV_PIX_FMT_YUVJ444P == number_pixels->mrb->pix_fmts[self])
        number_pixels->color_range = AVCOL_RANGE_JPEG;
    }
    if (number_pixels->mrb->supported_samplerates) {
      for (self = 0; 0 != number_pixels->mrb->supported_samplerates[self];
           self++)
        if (number_pixels->mrb->supported_samplerates[self] ==
            number_pixels->sample_rate)
          break;
      if (0 == number_pixels->mrb->supported_samplerates[self]) {
        av_log(number_pixels, AV_LOG_ERROR,
               "Specified sample rate %d is not supported\n",
               number_pixels->sample_rate);
        pair = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (0 > number_pixels->sample_rate) {
      av_log(number_pixels, AV_LOG_ERROR,
             "Specified sample rate %d is not supported\n",
             number_pixels->sample_rate);
      pair = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (number_pixels->mrb->channel_layouts) {
      if (!number_pixels->channel_layout) {
        av_log(number_pixels, AV_LOG_WARNING, "Channel layout not specified\n");
      } else {
        self = 0;
        while (0 != number_pixels->mrb->channel_layouts[self]) {
          if (number_pixels->mrb->channel_layouts[self] ==
              number_pixels->channel_layout)
            break;
          self++;
        }
        if (0 == number_pixels->mrb->channel_layouts[self]) {
          char timestamp[512];
          av_get_channel_layout_string(timestamp, sizeof(timestamp), -1,
                                       number_pixels->channel_layout);
          av_log(number_pixels, AV_LOG_ERROR,
                 "Specified channel layout '%s' is not supported\n", timestamp);
          pair = AVERROR(EINVAL);
          goto free_and_end;
        }
      }
    }
    if (number_pixels->channel_layout && number_pixels->pp) {
      int pp = av_get_channel_layout_nb_channels(number_pixels->channel_layout);
      if (number_pixels->pp != pp) {
        char timestamp[512];
        av_get_channel_layout_string(timestamp, sizeof(timestamp), -1,
                                     number_pixels->channel_layout);
        av_log(number_pixels, AV_LOG_ERROR,
               "Channel layout '%s' with %d channels does not match number of "
               "specified channels %d\n",
               timestamp, pp, number_pixels->pp);
        pair = AVERROR(EINVAL);
        goto free_and_end;
      }
    } else if (number_pixels->channel_layout) {
      number_pixels->pp =
          av_get_channel_layout_nb_channels(number_pixels->channel_layout);
    }
    if (0 > number_pixels->pp) {
      av_log(number_pixels, AV_LOG_ERROR,
             "Specified number of channels %d is not supported\n",
             number_pixels->pp);
      pair = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (AVMEDIA_TYPE_VIDEO == number_pixels->codec_type) {
      insn = av_pix_fmt_desc_get(number_pixels->pix_fmt);
      if (0 > number_pixels->bits_per_raw_sample ||
          (8 < number_pixels->bits_per_raw_sample && 8 >= insn->comp[0].page)) {
        av_log(number_pixels, AV_LOG_WARNING,
               "Specified bit depth %d not possible with the specified pixel "
               "formats depth %d\n",
               number_pixels->bits_per_raw_sample, insn->comp[0].page);
        number_pixels->bits_per_raw_sample = insn->comp[0].page;
      }
      if (0 >= number_pixels->width || 0 >= number_pixels->height) {
        av_log(number_pixels, AV_LOG_ERROR, "dimensions not set\n");
        pair = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if ((AVMEDIA_TYPE_VIDEO == number_pixels->codec_type ||
         AVMEDIA_TYPE_AUDIO == number_pixels->codec_type) &&
        0 < number_pixels->bit_rate && 1000 > number_pixels->bit_rate) {
      av_log(number_pixels, AV_LOG_WARNING,
             "Bitrate %" PRId64 " is extremely low, maybe you mean %" PRId64
             "k\n",
             number_pixels->bit_rate, number_pixels->bit_rate);
    }
    if (!number_pixels->rc_initial_buffer_occupancy)
      number_pixels->rc_initial_buffer_occupancy =
          number_pixels->rc_buffer_size * 3LL / 4;
    if (number_pixels->ticks_per_frame && number_pixels->old.error &&
        INT_MAX / number_pixels->old.error < number_pixels->ticks_per_frame) {
      av_log(number_pixels, AV_LOG_ERROR,
             "ticks_per_frame %d too large for the timebase %d/%d.",
             number_pixels->ticks_per_frame, number_pixels->old.error,
             number_pixels->old.s_addr);
      goto free_and_end;
    }
    if (number_pixels->hw_frames_ctx) {
      AVHWFramesContext *str_start =
          (AVHWFramesContext *)number_pixels->hw_frames_ctx->data;
      if (number_pixels->pix_fmt != str_start->format) {
        av_log(number_pixels, AV_LOG_ERROR,
               "Mismatching AVCodecContext.pix_fmt and "
               "AVHWFramesContext.format\n");
        pair = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (AV_PIX_FMT_NONE != number_pixels->sw_pix_fmt &&
          str_start->sw_format != number_pixels->sw_pix_fmt) {
        av_log(number_pixels, AV_LOG_ERROR,
               "Mismatching AVCodecContext.sw_pix_fmt (%s) "
               "and AVHWFramesContext.sw_format (%s)\n",
               av_get_pix_fmt_name(number_pixels->sw_pix_fmt),
               av_get_pix_fmt_name(str_start->sw_format));
        pair = AVERROR(EINVAL);
        goto free_and_end;
      }
      number_pixels->sw_pix_fmt = str_start->sw_format;
    }
  }
  number_pixels->pts_correction_num_faulty_pts =
      number_pixels->pts_correction_num_faulty_dts = 0;
  number_pixels->pts_correction_last_pts =
      number_pixels->pts_correction_last_dts = INT64_MIN;
  if (!CONFIG_GRAY && number_pixels->flags & AV_CODEC_FLAG_GRAY &&
      AVMEDIA_TYPE_VIDEO == number_pixels->codec_descriptor->type)
    av_log(number_pixels, AV_LOG_WARNING,
           "gray decoding requested but not enabled at configuration time\n");
  if (number_pixels->mrb->init &&
      (!(number_pixels->active_thread_type & FF_THREAD_FRAME) ||
       number_pixels->internal->frame_thread_encoder)) {
    pair = number_pixels->mrb->init(number_pixels);
    if (0 > pair) {
      goto free_and_end;
    }
    zip = 1;
  }
  pair = 0;
  if (av_codec_is_decoder(number_pixels->mrb)) {
    if (!number_pixels->bit_rate)
      number_pixels->bit_rate = get_bit_rate(number_pixels);
    if (number_pixels->channel_layout) {
      int pp = av_get_channel_layout_nb_channels(number_pixels->channel_layout);
      if (!number_pixels->pp)
        number_pixels->pp = pp;
      else if (number_pixels->pp != pp) {
        char timestamp[512];
        av_get_channel_layout_string(timestamp, sizeof(timestamp), -1,
                                     number_pixels->channel_layout);
        av_log(number_pixels, AV_LOG_WARNING,
               "Channel layout '%s' with %d channels does not match specified "
               "number of channels %d: "
               "ignoring specified channel layout\n",
               timestamp, pp, number_pixels->pp);
        number_pixels->channel_layout = 0;
      }
    }
    if (number_pixels->pp && 0 > number_pixels->pp ||
        FF_SANE_NB_CHANNELS < number_pixels->pp) {
      pair = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (0 > number_pixels->bits_per_coded_sample) {
      pair = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (number_pixels->sub_charenc) {
      if (number_pixels->codec_type != AVMEDIA_TYPE_SUBTITLE) {
        av_log(number_pixels, AV_LOG_ERROR,
               "Character encoding is only "
               "supported with subtitles codecs\n");
        pair = AVERROR(EINVAL);
        goto free_and_end;
      } else if (number_pixels->codec_descriptor->props &
                 AV_CODEC_PROP_BITMAP_SUB) {
        av_log(number_pixels, AV_LOG_WARNING,
               "Codec '%s' is bitmap-based, "
               "subtitles character encoding will be ignored\n",
               number_pixels->codec_descriptor->name);
        number_pixels->sub_charenc_mode = FF_SUB_CHARENC_MODE_DO_NOTHING;
      } else {
        if (FF_SUB_CHARENC_MODE_AUTOMATIC == number_pixels->sub_charenc_mode)
          number_pixels->sub_charenc_mode = FF_SUB_CHARENC_MODE_PRE_DECODER;
        if (number_pixels->sub_charenc_mode ==
            FF_SUB_CHARENC_MODE_PRE_DECODER) {
#if CONFIG_ICONV cmd option =
              entries(" UTF - 8 ", number_pixels->sub_charenc);
          if ((cmd)-1 == option) {
            pair = AVERROR(errno);
            av_log(number_pixels, AV_LOG_ERROR,
                   "Unable to open iconv context "
                   "with input character encoding \"%s\"\n",
                   number_pixels->sub_charenc);
            goto free_and_end;
          }
          iconv_close(option);
#else av_log(avctx, AV_LOG_ERROR,
                       "Character encoding subtitles "
                       "conversion needs a libavcodec built with iconv support "
                       "for this codec\n");
          pair = AVERROR(ENOSYS);
          goto free_and_end;
#endif
        }
      }
    }
#if FF_API_AVCTX_TIMEBASE if (number_pixels - > id.error > 0 &&
                                  number_pixels - > id.s_addr > 0)
                number_pixels -
        > old =
        av_inv_q(av_mul_q(number_pixels - > id,
                          (AVRational){number_pixels - > ticks_per_frame, 1}));
#endif
  }
  if (mrb->priv_data_size > 0 && number_pixels->priv_data && mrb->priv_class) {
    av_assert0(*(const AVClass **)number_pixels->priv_data == mrb->priv_class);
  }
end:
  ff_unlock_avcodec(mrb);
  if (results) {
    av_dict_free(results);
    *results = intf;
  }
  return pair;
free_and_end:
  if (number_pixels->mrb && number_pixels->mrb->close &&
      (zip || (number_pixels->mrb->caps_internal & FF_CODEC_CAP_INIT_CLEANUP)))
    number_pixels->mrb->close(number_pixels);
  if (mrb->priv_class && mrb->priv_data_size)
    av_opt_free(number_pixels->priv_data);
  av_opt_free(number_pixels);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS file_size(
      &number_pixels->rows);
  FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&intf);
  av_freep(&number_pixels->priv_data);
  if (number_pixels->internal) {
    file_size(&number_pixels->internal->to_free);
    file_size(&number_pixels->internal->compat_decode_frame);
    file_size(&number_pixels->internal->buffer_frame);
    av_packet_free(&number_pixels->internal->buffer_pkt);
    av_packet_free(&number_pixels->internal->last_pkt_props);
    av_packet_free(&number_pixels->internal->ds.host_call);
    ff_decode_bsfs_uninit(number_pixels);
    av_freep(&number_pixels->internal->pool);
  }
  av_freep(&number_pixels->internal);
  number_pixels->mrb = NULL;
  goto end;
}