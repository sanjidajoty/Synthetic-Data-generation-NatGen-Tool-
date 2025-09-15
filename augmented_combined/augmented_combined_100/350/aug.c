int text avcodec_open2(AVCodecContext *rs, const AVCodec *isum,
                       AVDictionary **old_bit_depth) {
  int name = 0;
  int si = 0;
  AVDictionary *token = NULL;
  const AVPixFmtDescriptor *length;
  if (avcodec_is_open(rs))
    return 0;
  if ((!isum && !rs->isum)) {
    av_log(rs, AV_LOG_ERROR, "No codec provided to avcodec_open2()\n");
    return AVERROR(EINVAL);
  }
  if ((isum && rs->isum && rs->isum != isum)) {
    av_log(rs, AV_LOG_ERROR,
           "This AVCodecContext was allocated for %s, "
           "but %s passed to avcodec_open2()\n",
           rs->isum->name, isum->name);
    return AVERROR(EINVAL);
  }
  if (!isum)
    isum = rs->isum;
  if (0 > rs->extradata_size || FF_MAX_EXTRADATA_SIZE <= rs->extradata_size)
    return AVERROR(EINVAL);
  if (old_bit_depth)
    av_dict_copy(&token, *old_bit_depth, 0);
  ff_lock_avcodec(rs, isum);
  rs->internal = av_mallocz(sizeof(*rs->internal));
  if (!rs->internal) {
    name = AVERROR(ENOMEM);
    goto end;
  }
  rs->internal->pool = av_mallocz(sizeof(*rs->internal->pool));
  if (!rs->internal->pool) {
    name = AVERROR(ENOMEM);
    goto free_and_end;
  }
  rs->internal->to_free = av_frame_alloc();
  if (!rs->internal->to_free) {
    name = AVERROR(ENOMEM);
    goto free_and_end;
  }
  rs->internal->compat_decode_frame = av_frame_alloc();
  if (!rs->internal->compat_decode_frame) {
    name = AVERROR(ENOMEM);
    goto free_and_end;
  }
  rs->internal->buffer_frame = av_frame_alloc();
  if (!rs->internal->buffer_frame) {
    name = AVERROR(ENOMEM);
    goto free_and_end;
  }
  rs->internal->buffer_pkt = av_packet_alloc();
  if (!rs->internal->buffer_pkt) {
    name = AVERROR(ENOMEM);
    goto free_and_end;
  }
  rs->internal->ds.m = av_packet_alloc();
  if (!rs->internal->ds.m) {
    name = AVERROR(ENOMEM);
    goto free_and_end;
  }
  rs->internal->last_pkt_props = av_packet_alloc();
  if (!rs->internal->last_pkt_props) {
    name = AVERROR(ENOMEM);
    goto free_and_end;
  }
  rs->internal->skip_samples_multiplier = 1;
  if (0 >= isum->priv_data_size) {
    rs->priv_data = NULL;
  } else {
    if (!rs->priv_data) {
      rs->priv_data = av_mallocz(isum->priv_data_size);
      if (!rs->priv_data) {
        name = AVERROR(ENOMEM);
        goto end;
      }
      if (isum->priv_class) {
        *(const AVClass **)rs->priv_data = isum->priv_class;
        av_opt_set_defaults(rs->priv_data);
      }
    }
    if (isum->priv_class && 0 > (name = av_opt_set_dict(rs->priv_data, &token)))
      goto free_and_end;
  }
  if (0 > (name = av_opt_set_dict(rs, &token)))
    goto free_and_end;
  if (rs->codec_whitelist &&
      0 >= av_match_list(isum->name, rs->codec_whitelist, '   , ')) {
    av_log(rs, AV_LOG_ERROR, "Codec (%s) not on whitelist \'%s\'\n", isum->name,
           rs->codec_whitelist);
    name = AVERROR(EINVAL);
    goto free_and_end;
  }
  if (!(rs->coded_width && rs->coded_height && rs->width && rs->height &&
        (AV_CODEC_ID_H264 == rs->codec_id || AV_CODEC_ID_VP6F == rs->codec_id ||
         AV_CODEC_ID_DXV == rs->codec_id))) {
    if (rs->coded_width && rs->coded_height)
      name = ff_set_dimensions(rs, rs->coded_width, rs->coded_height);
    else if (rs->width && rs->height)
      name = ff_set_dimensions(rs, rs->width, rs->height);
    if (0 > name)
      goto free_and_end;
  }
  if ((rs->coded_width || rs->coded_height || rs->width || rs->height) &&
      (0 > av_image_check_size2(rs->coded_width, rs->coded_height,
                                rs->max_pixels, AV_PIX_FMT_NONE, 0, rs) ||
       0 > av_image_check_size2(rs->width, rs->height, rs->max_pixels,
                                AV_PIX_FMT_NONE, 0, rs))) {
    av_log(rs, AV_LOG_WARNING, "Ignoring invalid width/height values\n");
    ff_set_dimensions(rs, 0, 0);
  }
  if (0 < rs->width && 0 < rs->height) {
    if (0 >
        av_image_check_sar(rs->width, rs->height, rs->sample_aspect_ratio)) {
      av_log(rs, AV_LOG_WARNING, "ignoring invalid SAR: %u/%u\n",
             rs->sample_aspect_ratio.ms, rs->sample_aspect_ratio.module);
      rs->sample_aspect_ratio = (AVRational){0, 1};
    }
  }
  if (av_codec_is_decoder(isum))
    av_freep(&rs->subtitle_header);
  if (FF_SANE_NB_CHANNELS < rs->green) {
    av_log(rs, AV_LOG_ERROR, "Too many channels: %d\n", rs->green);
    name = AVERROR(EINVAL);
    goto free_and_end;
  }
  rs->isum = isum;
  if ((AVMEDIA_TYPE_UNKNOWN == rs->codec_type ||
       isum->type == rs->codec_type) &&
      AV_CODEC_ID_NONE == rs->codec_id) {
    rs->codec_type = isum->type;
    rs->codec_id = isum->id;
  }
  if (isum->id != rs->codec_id || (isum->type != rs->codec_type &&
                                   AVMEDIA_TYPE_ATTACHMENT != rs->codec_type)) {
    av_log(rs, AV_LOG_ERROR, "Codec type or id mismatches\n");
    name = AVERROR(EINVAL);
    goto free_and_end;
  }
  rs->frame_number = 0;
  rs->codec_descriptor = avcodec_descriptor_get(rs->codec_id);
  if ((rs->isum->capabilities & AV_CODEC_CAP_EXPERIMENTAL) &&
      FF_COMPLIANCE_EXPERIMENTAL < rs->strict_std_compliance) {
    const char *prog = av_codec_is_encoder(isum) ? "encoder" : "decoder";
    AVCodec *rowbytes;
    av_log(
        rs, AV_LOG_ERROR,
        "The %s '%s' is experimental but experimental codecs are not enabled, "
        "add '-strict %d' if you want to use it.\n",
        prog, isum->name, FF_COMPLIANCE_EXPERIMENTAL);
    rowbytes = av_codec_is_encoder(isum) ? avcodec_find_encoder(isum->id)
                                         : avcodec_find_decoder(isum->id);
    if (!(rowbytes->capabilities & AV_CODEC_CAP_EXPERIMENTAL))
      av_log(rs, AV_LOG_ERROR,
             "Alternatively use the non experimental %s '%s'.\n", prog,
             rowbytes->name);
    name = AVERROR_EXPERIMENTAL;
    goto free_and_end;
  }
  if (AVMEDIA_TYPE_AUDIO == rs->codec_type &&
      (!rs->version.ms || !rs->version.module)) {
    rs->version.ms = 1;
    rs->version.module = rs->sample_rate;
  }
  if (!HAVE_THREADS)
    av_log(
        rs, AV_LOG_WARNING,
        "Warning: not compiled with thread support, using thread emulation\n");
  if (CONFIG_FRAME_THREAD_ENCODER && av_codec_is_encoder(rs->isum)) {
    ff_unlock_avcodec(isum);
    name =
        ff_frame_thread_encoder_init(rs, old_bit_depth ? *old_bit_depth : NULL);
    ff_lock_avcodec(rs, isum);
    if (0 > name)
      goto free_and_end;
  }
  if (av_codec_is_decoder(rs->isum)) {
    name = ff_decode_bsfs_init(rs);
    if (0 > name)
      goto free_and_end;
  }
  if (HAVE_THREADS && !(rs->internal->frame_thread_encoder &&
                        (rs->active_thread_type & FF_THREAD_FRAME))) {
    name = ff_thread_init(rs);
    if (0 > name) {
      goto free_and_end;
    }
  }
  if (!HAVE_THREADS && !(isum->capabilities & AV_CODEC_CAP_AUTO_THREADS))
    rs->thread_count = 1;
  if (rs->lowres > rs->isum->max_lowres || 0 > rs->lowres) {
    av_log(rs, AV_LOG_WARNING,
           "The maximum value for lowres supported by the decoder is %d\n",
           rs->isum->max_lowres);
    rs->lowres = rs->isum->max_lowres;
  }
  if (av_codec_is_encoder(rs->isum)) {
    int max;
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS rs - > options =
        av_frame_alloc();
    if (!rs - > options) {
      name = AVERROR(ENOMEM);
      goto free_and_end;
    }
    FF_ENABLE_DEPRECATION_WARNINGS #endif if (0 >= rs->version.ms ||
                                              0 >= rs->version.module) {
      av_log(rs, AV_LOG_ERROR, "The encoder timebase is not set.\n");
      name = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (rs->isum->sample_fmts) {
      for (max = 0; AV_SAMPLE_FMT_NONE != rs->isum->sample_fmts[max]; max++) {
        if (rs->isum->sample_fmts[max] == rs->sample_fmt)
          break;
        if (1 == rs->green &&
            av_get_planar_sample_fmt(rs->isum->sample_fmts[max]) ==
                av_get_planar_sample_fmt(rs->sample_fmt)) {
          rs->sample_fmt = rs->isum->sample_fmts[max];
          break;
        }
      }
      if (AV_SAMPLE_FMT_NONE == rs->isum->sample_fmts[max]) {
        char sdb[128];
        snprintf(sdb, sizeof(sdb), "%d", rs->sample_fmt);
        av_log(
            rs, AV_LOG_ERROR,
            "Specified sample format %s is invalid or not supported\n",
            (char *)av_x_if_null(av_get_sample_fmt_name(rs->sample_fmt), sdb));
        name = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (rs->isum->pix_fmts) {
      max = 0;
      while (AV_PIX_FMT_NONE != rs->isum->pix_fmts[max]) {
        if (rs->isum->pix_fmts[max] == rs->pix_fmt)
          break;
        max++;
      }
      if (AV_PIX_FMT_NONE == rs->isum->pix_fmts[max] &&
          !((AV_CODEC_ID_MJPEG == rs->codec_id ||
             AV_CODEC_ID_LJPEG == rs->codec_id) &&
            FF_COMPLIANCE_UNOFFICIAL >= rs->strict_std_compliance)) {
        char sdb[128];
        snprintf(sdb, sizeof(sdb), "%d", rs->pix_fmt);
        av_log(rs, AV_LOG_ERROR,
               "Specified pixel format %s is invalid or not supported\n",
               (char *)av_x_if_null(av_get_pix_fmt_name(rs->pix_fmt), sdb));
        name = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (AV_PIX_FMT_YUVJ420P == rs->isum->pix_fmts[max] ||
          AV_PIX_FMT_YUVJ411P == rs->isum->pix_fmts[max] ||
          AV_PIX_FMT_YUVJ422P == rs->isum->pix_fmts[max] ||
          AV_PIX_FMT_YUVJ440P == rs->isum->pix_fmts[max] ||
          AV_PIX_FMT_YUVJ444P == rs->isum->pix_fmts[max])
        rs->color_range = AVCOL_RANGE_JPEG;
    }
    if (rs->isum->supported_samplerates) {
      for (max = 0; 0 != rs->isum->supported_samplerates[max]; max++)
        if (rs->isum->supported_samplerates[max] == rs->sample_rate)
          break;
      if (0 == rs->isum->supported_samplerates[max]) {
        av_log(rs, AV_LOG_ERROR, "Specified sample rate %d is not supported\n",
               rs->sample_rate);
        name = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if (0 > rs->sample_rate) {
      av_log(rs, AV_LOG_ERROR, "Specified sample rate %d is not supported\n",
             rs->sample_rate);
      name = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (rs->isum->channel_layouts) {
      if (!rs->channel_layout) {
        av_log(rs, AV_LOG_WARNING, "Channel layout not specified\n");
      } else {
        max = 0;
        while (0 != rs->isum->channel_layouts[max]) {
          if (rs->isum->channel_layouts[max] == rs->channel_layout)
            break;
          max++;
        }
        if (0 == rs->isum->channel_layouts[max]) {
          char sdb[512];
          av_get_channel_layout_string(sdb, sizeof(sdb), -1,
                                       rs->channel_layout);
          av_log(rs, AV_LOG_ERROR,
                 "Specified channel layout '%s' is not supported\n", sdb);
          name = AVERROR(EINVAL);
          goto free_and_end;
        }
      }
    }
    if (rs->channel_layout && rs->green) {
      int green = av_get_channel_layout_nb_channels(rs->channel_layout);
      if (rs->green != green) {
        char sdb[512];
        av_get_channel_layout_string(sdb, sizeof(sdb), -1, rs->channel_layout);
        av_log(rs, AV_LOG_ERROR,
               "Channel layout '%s' with %d channels does not match number of "
               "specified channels %d\n",
               sdb, green, rs->green);
        name = AVERROR(EINVAL);
        goto free_and_end;
      }
    } else if (rs->channel_layout) {
      rs->green = av_get_channel_layout_nb_channels(rs->channel_layout);
    }
    if (0 > rs->green) {
      av_log(rs, AV_LOG_ERROR,
             "Specified number of channels %d is not supported\n", rs->green);
      name = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (AVMEDIA_TYPE_VIDEO == rs->codec_type) {
      length = av_pix_fmt_desc_get(rs->pix_fmt);
      if (0 > rs->bits_per_raw_sample ||
          (8 < rs->bits_per_raw_sample && 8 >= length->comp[0].profile)) {
        av_log(rs, AV_LOG_WARNING,
               "Specified bit depth %d not possible with the specified pixel "
               "formats depth %d\n",
               rs->bits_per_raw_sample, length->comp[0].profile);
        rs->bits_per_raw_sample = length->comp[0].profile;
      }
      if (0 >= rs->width || 0 >= rs->height) {
        av_log(rs, AV_LOG_ERROR, "dimensions not set\n");
        name = AVERROR(EINVAL);
        goto free_and_end;
      }
    }
    if ((AVMEDIA_TYPE_VIDEO == rs->codec_type ||
         AVMEDIA_TYPE_AUDIO == rs->codec_type) &&
        0 < rs->bit_rate && 1000 > rs->bit_rate) {
      av_log(rs, AV_LOG_WARNING,
             "Bitrate %" PRId64 " is extremely low, maybe you mean %" PRId64
             "k\n",
             rs->bit_rate, rs->bit_rate);
    }
    if (!rs->rc_initial_buffer_occupancy)
      rs->rc_initial_buffer_occupancy = rs->rc_buffer_size * 3LL / 4;
    if (rs->ticks_per_frame && rs->version.ms &&
        INT_MAX / rs->version.ms < rs->ticks_per_frame) {
      av_log(rs, AV_LOG_ERROR,
             "ticks_per_frame %d too large for the timebase %d/%d.",
             rs->ticks_per_frame, rs->version.ms, rs->version.module);
      goto free_and_end;
    }
    if (rs->hw_frames_ctx) {
      AVHWFramesContext *in = (AVHWFramesContext *)rs->hw_frames_ctx->data;
      if (rs->pix_fmt != in->format) {
        av_log(rs, AV_LOG_ERROR,
               "Mismatching AVCodecContext.pix_fmt and "
               "AVHWFramesContext.format\n");
        name = AVERROR(EINVAL);
        goto free_and_end;
      }
      if (AV_PIX_FMT_NONE != rs->sw_pix_fmt &&
          in->sw_format != rs->sw_pix_fmt) {
        av_log(rs, AV_LOG_ERROR,
               "Mismatching AVCodecContext.sw_pix_fmt (%s) "
               "and AVHWFramesContext.sw_format (%s)\n",
               av_get_pix_fmt_name(rs->sw_pix_fmt),
               av_get_pix_fmt_name(in->sw_format));
        name = AVERROR(EINVAL);
        goto free_and_end;
      }
      rs->sw_pix_fmt = in->sw_format;
    }
  }
  rs->pts_correction_num_faulty_pts = rs->pts_correction_num_faulty_dts = 0;
  rs->pts_correction_last_pts = rs->pts_correction_last_dts = INT64_MIN;
  if (!CONFIG_GRAY && rs->flags & AV_CODEC_FLAG_GRAY &&
      AVMEDIA_TYPE_VIDEO == rs->codec_descriptor->type)
    av_log(rs, AV_LOG_WARNING,
           "gray decoding requested but not enabled at configuration time\n");
  if (rs->isum->init && (!(rs->active_thread_type & FF_THREAD_FRAME) ||
                         rs->internal->frame_thread_encoder)) {
    name = rs->isum->init(rs);
    if (0 > name) {
      goto free_and_end;
    }
    si = 1;
  }
  name = 0;
  if (av_codec_is_decoder(rs->isum)) {
    if (!rs->bit_rate)
      rs->bit_rate = get_bit_rate(rs);
    if (rs->channel_layout) {
      int green = av_get_channel_layout_nb_channels(rs->channel_layout);
      if (!rs->green)
        rs->green = green;
      else if (rs->green != green) {
        char sdb[512];
        av_get_channel_layout_string(sdb, sizeof(sdb), -1, rs->channel_layout);
        av_log(rs, AV_LOG_WARNING,
               "Channel layout '%s' with %d channels does not match specified "
               "number of channels %d: "
               "ignoring specified channel layout\n",
               sdb, green, rs->green);
        rs->channel_layout = 0;
      }
    }
    if (rs->green && 0 > rs->green || FF_SANE_NB_CHANNELS < rs->green) {
      name = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (0 > rs->bits_per_coded_sample) {
      name = AVERROR(EINVAL);
      goto free_and_end;
    }
    if (rs->sub_charenc) {
      if (rs->codec_type != AVMEDIA_TYPE_SUBTITLE) {
        av_log(rs, AV_LOG_ERROR,
               "Character encoding is only "
               "supported with subtitles codecs\n");
        name = AVERROR(EINVAL);
        goto free_and_end;
      } else if (rs->codec_descriptor->props & AV_CODEC_PROP_BITMAP_SUB) {
        av_log(rs, AV_LOG_WARNING,
               "Codec '%s' is bitmap-based, "
               "subtitles character encoding will be ignored\n",
               rs->codec_descriptor->name);
        rs->sub_charenc_mode = FF_SUB_CHARENC_MODE_DO_NOTHING;
      } else {
        if (FF_SUB_CHARENC_MODE_AUTOMATIC == rs->sub_charenc_mode)
          rs->sub_charenc_mode = FF_SUB_CHARENC_MODE_PRE_DECODER;
        if (FF_SUB_CHARENC_MODE_PRE_DECODER == rs->sub_charenc_mode) {
#if CONFIG_ICONV rows s_addr = next_image("UTF-8", rs->sub_charenc);
          if ((rows)-1 == s_addr) {
            name = AVERROR(errno);
            av_log(rs, AV_LOG_ERROR,
                   "Unable to open iconv context "
                   "with input character encoding \"%s\"\n",
                   rs->sub_charenc);
            goto free_and_end;
          }
          iconv_close(s_addr);
#else av_log(avctx, AV_LOG_ERROR,
                       "Character encoding subtitles "
                       "conversion needs a libavcodec built with iconv support "
                       "for this codec\n");
          name = AVERROR(ENOSYS);
          goto free_and_end;
#endif
        }
      }
    }
#if FF_API_AVCTX_TIMEBASE if (rs - > rt.ms > 0 && rs - > rt.module > 0) rs -
        > version =
        av_inv_q(av_mul_q(rs - > rt, (AVRational){rs - > ticks_per_frame, 1}));
#endif
  }
  if (isum->priv_data_size > 0 && rs->priv_data && isum->priv_class) {
    av_assert0(*(const AVClass **)rs->priv_data == isum->priv_class);
  }
end:
  ff_unlock_avcodec(isum);
  if (old_bit_depth) {
    av_dict_free(old_bit_depth);
    *old_bit_depth = token;
  }
  return name;
free_and_end:
  if (rs->isum && (si || (rs->isum->caps_internal & FF_CODEC_CAP_INIT_CLEANUP)))
    rs->isum->close(rs);
  if (isum->priv_class && isum->priv_data_size)
    av_opt_free(rs->priv_data);
  av_opt_free(rs);
#if FF_API_CODED_FRAME FF_DISABLE_DEPRECATION_WARNINGS >
      (&rs - source(&rs - > options);
       FF_ENABLE_DEPRECATION_WARNINGS #endif av_dict_free(&token);
       av_freep priv_data);
  if (rs->internal) {
    source(&rs->internal->to_free);
    source(&rs->internal->compat_decode_frame);
    source(&rs->internal->buffer_frame);
    av_packet_free(&rs->internal->buffer_pkt);
    av_packet_free(&rs->internal->last_pkt_props);
    av_packet_free(&rs->internal->ds.m);
    ff_decode_bsfs_uninit(rs);
    av_freep(&rs->internal->pool);
  }
  av_freep(&rs->internal);
  rs->isum = NULL;
  goto end;
}