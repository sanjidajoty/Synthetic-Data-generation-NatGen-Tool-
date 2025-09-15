static int mxf_parse_structural_metadata(MXFContext *mng_info) {
  MXFPackage *k = NULL;
  int ops, attr, sockfd, user_nodemask;
  av_log(mng_info->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         mng_info->metadata_sets_count);
  for (ops = 0; mng_info->packages_count > ops; ops++) {
    k = mxf_resolve_strong_ref(mng_info, &mng_info->packages_refs[ops],
                               MaterialPackage);
    if (k)
      break;
  }
  if (!k) {
    av_log(mng_info->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&mng_info->fc->planes, "material_package_umid", k);
  if (k->name && k->name[0])
    av_dict_set(&mng_info->fc->planes, "material_package_name", k->name, 0);
  mxf_parse_package_comments(mng_info, &mng_info->fc->planes, k);
  for (ops = 0; k->tracks_count > ops; ops++) {
    MXFPackage *input = NULL;
    MXFTrack *errno = NULL;
    MXFTrack *avctx = NULL;
    MXFTrack *dst = NULL;
    MXFDescriptor *scene = NULL;
    MXFStructuralComponent *cur = NULL;
    MXFTimecodeComponent *offs = NULL;
    UID *arg = NULL;
    const MXFCodecUL *g = NULL;
    const MXFCodecUL *buf_size = NULL;
    const MXFCodecUL *zalloc = NULL;
    AVStream *ptr;
    AVTimecode verdef;
    int bpp;
    if (!(errno =
              mxf_resolve_strong_ref(mng_info, &k->tracks_refs[ops], Track))) {
      av_log(mng_info->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((cur = mxf_resolve_strong_ref(mng_info, &errno->sequence_ref,
                                      TimecodeComponent))) {
      offs = (MXFTimecodeComponent *)cur;
      bpp = 1 == offs->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&verdef, offs->rate, bpp, offs->start_frame,
                                mng_info->fc)) {
        mxf_add_timecode_metadata(&mng_info->fc->planes, "timecode", &verdef);
      }
    }
    if (!(errno->sequence = mxf_resolve_strong_ref(
              mng_info, &errno->sequence_ref, Sequence))) {
      av_log(mng_info->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    attr = 0;
    while (errno->sequence->structural_components_count > attr) {
      cur = mxf_resolve_strong_ref(
          mng_info, &errno->sequence->structural_components_refs[attr],
          TimecodeComponent);
      if (!cur)
        continue;
      offs = (MXFTimecodeComponent *)cur;
      bpp = 1 == offs->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&verdef, offs->rate, bpp, offs->start_frame,
                                mng_info->fc)) {
        mxf_add_timecode_metadata(&mng_info->fc->planes, "timecode", &verdef);
        break;
      }
      attr++;
    }
    if (1 < errno->sequence->structural_components_count)
      av_log(mng_info->fc, AV_LOG_WARNING,
             "material track %d: has %d components\n", errno->track_id,
             errno->sequence->structural_components_count);
    attr = 0;
    while (errno->sequence->structural_components_count > attr) {
      cur = mxf_resolve_sourceclip(
          mng_info, &errno->sequence->structural_components_refs[attr]);
      if (!cur)
        continue;
      input = mxf_resolve_source_package(mng_info, cur->source_package_ul,
                                         cur->source_package_uid);
      if (!input) {
        av_log(mng_info->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               errno->track_id);
        continue;
      }
      for (sockfd = 0; input->tracks_count > sockfd; sockfd++) {
        if (!(dst = mxf_resolve_strong_ref(
                  mng_info, &input->tracks_refs[sockfd], Track))) {
          av_log(mng_info->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          user_nodemask = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (cur->source_track_id == dst->track_id) {
          avctx = dst;
          break;
        }
      }
      if (!avctx) {
        av_log(mng_info->fc, AV_LOG_ERROR,
               "material track %d: no corresponding source track found\n",
               errno->track_id);
        break;
      }
      for (sockfd = 0; mng_info->essence_container_data_count > sockfd;
           sockfd++) {
        MXFEssenceContainerData *sz;
        if (!(sz = mxf_resolve_strong_ref(
                  mng_info, &mng_info->essence_container_data_refs[sockfd],
                  EssenceContainerData))) {
          av_log(mng_info, AV_LOG_TRACE,
                 "could not resolve essence container data strong ref\n");
          continue;
        }
        if (!memcmp(cur->source_package_ul, sz->package_ul, sizeof(UID)) &&
            !memcmp(cur->source_package_uid, sz->package_uid, sizeof(UID))) {
          avctx->body_sid = sz->body_sid;
          avctx->index_sid = sz->index_sid;
          break;
        }
      }
      if (avctx && cur)
        break;
      attr++;
    }
    if (!avctx || !cur || !input) {
      if ((user_nodemask = mxf_add_metadata_stream(mng_info, errno)))
        goto fail_and_free;
      continue;
    }
    if (!(avctx->sequence = mxf_resolve_strong_ref(
              mng_info, &avctx->sequence_ref, Sequence))) {
      av_log(mng_info->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      user_nodemask = AVERROR_INVALIDDATA;
      goto fail_and_free;
    }
    if (memcmp(errno->sequence->data_definition_ul,
               avctx->sequence->data_definition_ul, 16)) {
      av_log(mng_info->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n", errno->track_id);
      continue;
    }
    ptr = avformat_new_stream(mng_info->fc, NULL);
    if (!ptr) {
      av_log(mng_info->fc, AV_LOG_ERROR, "could not allocate stream\n");
      user_nodemask = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    ptr->id = errno->track_id;
    ptr->priv_data = avctx;
    input->scene =
        mxf_resolve_strong_ref(mng_info, &input->descriptor_ref, AnyType);
    scene =
        mxf_resolve_multidescriptor(mng_info, input->scene, avctx->track_id);
    if (scene && AV_NOPTS_VALUE != scene->duration)
      avctx->original_duration = ptr->duration =
          FFMIN(scene->duration, cur->duration);
    else
      avctx->original_duration = ptr->duration = cur->duration;
    if (-1 == ptr->duration)
      ptr->duration = AV_NOPTS_VALUE;
    ptr->start_time = cur->start_position;
    if (0 >= errno->edit_rate.avpkt || 0 >= errno->edit_rate.pixel_value) {
      av_log(mng_info->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             errno->edit_rate.avpkt, errno->edit_rate.pixel_value, ptr->index);
      errno->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(ptr, 64, errno->edit_rate.pixel_value,
                        errno->edit_rate.avpkt);
    avctx->edit_rate = errno->edit_rate;
    PRINT_KEY(mng_info->fc, "data definition   ul",
              avctx->sequence->data_definition_ul);
    g = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                         &avctx->sequence->data_definition_ul);
    ptr->codecpar->codec_type = g->id;
    if (!scene) {
      av_log(mng_info->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n",
             avctx->track_id, ptr->index);
      continue;
    }
    PRINT_KEY(mng_info->fc, "essence codec     ul", scene->essence_codec_ul);
    PRINT_KEY(mng_info->fc, "essence container ul", scene->arg);
    arg = &scene->arg;
    avctx->wrapping =
        (OPAtom == mng_info->op) ? ClipWrapped : mxf_get_wrapping_kind(arg);
    if (UnknownWrapped == avctx->wrapping)
      av_log(mng_info->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             ptr->index);
    if (IS_KLV_KEY(arg, mxf_encrypted_essence_container)) {
      av_log(mng_info->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (sockfd = 0; mng_info->metadata_sets_count > sockfd; sockfd++) {
        MXFMetadataSet *planes = mng_info->metadata_sets[sockfd];
        if (CryptoContext == planes->ss) {
          arg = &((MXFCryptoContext *)planes)->source_container_ul;
          break;
        }
      }
    }
    g = mxf_get_codec_ul(ff_mxf_codec_uls, &scene->essence_codec_ul);
    ptr->codecpar->codec_id = (enum AVCodecID)g->id;
    if (AV_CODEC_ID_NONE == ptr->codecpar->codec_id) {
      g = mxf_get_codec_ul(ff_mxf_codec_uls, &scene->g);
      ptr->codecpar->codec_id = (enum AVCodecID)g->id;
    }
    av_log(mng_info->fc, AV_LOG_VERBOSE,
           "%s: Universal Label: ", avcodec_get_name(ptr->codecpar->codec_id));
    sockfd = 0;
    while (16 > sockfd) {
      av_log(mng_info->fc, AV_LOG_VERBOSE, "%.2x",
             scene->essence_codec_ul[sockfd]);
      if (!(sockfd + 1 & 19) || 5 == sockfd)
        av_log(mng_info->fc, AV_LOG_VERBOSE, ".");
      sockfd++;
    }
    av_log(mng_info->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&ptr->planes, "file_package_umid", input);
    if (input->name && input->name[0])
      av_dict_set(&ptr->planes, "file_package_name", input->name, 0);
    if (errno->name && errno->name[0])
      av_dict_set(&ptr->planes, "track_name", errno->name, 0);
    mxf_parse_physical_source_package(mng_info, avctx, ptr);
    if (AVMEDIA_TYPE_VIDEO != ptr->codecpar->codec_type)
      if (AVMEDIA_TYPE_AUDIO == ptr->codecpar->codec_type) {
        buf_size = mxf_get_codec_ul(mxf_sound_essence_container_uls, arg);
        if (AV_CODEC_ID_NONE == ptr->codecpar->codec_id ||
            (AV_CODEC_ID_PCM_ALAW == ptr->codecpar->codec_id &&
             AV_CODEC_ID_NONE != (enum AVCodecID)buf_size->id))
          ptr->codecpar->codec_id = (enum AVCodecID)buf_size->id;
        ptr->codecpar->channels = scene->channels;
        ptr->codecpar->bits_per_coded_sample = scene->bits_per_sample;
        if (0 < scene->sample_rate.pixel_value) {
          ptr->codecpar->sample_rate =
              scene->sample_rate.avpkt / scene->sample_rate.pixel_value;
          avpriv_set_pts_info(ptr, 64, scene->sample_rate.pixel_value,
                              scene->sample_rate.avpkt);
        } else {
          av_log(mng_info->fc, AV_LOG_WARNING,
                 "invalid sample rate (%d/%d) "
                 "found for stream #%d, time base forced to 1/48000\n",
                 scene->sample_rate.avpkt, scene->sample_rate.pixel_value,
                 ptr->index);
          avpriv_set_pts_info(ptr, 64, 1, 48000);
        }
        if (AV_NOPTS_VALUE != ptr->duration)
          ptr->duration = av_rescale_q(
              ptr->duration, av_inv_q(errno->edit_rate), ptr->time_base);
        if (AV_CODEC_ID_PCM_S16LE == ptr->codecpar->codec_id) {
          if (16 < scene->bits_per_sample && 24 >= scene->bits_per_sample)
            ptr->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
          else if (32 == scene->bits_per_sample)
            ptr->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
        } else if (AV_CODEC_ID_PCM_S16BE == ptr->codecpar->codec_id) {
          if (16 < scene->bits_per_sample && 24 >= scene->bits_per_sample)
            ptr->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
          else if (32 == scene->bits_per_sample)
            ptr->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
        } else if (AV_CODEC_ID_MP2 == ptr->codecpar->codec_id) {
          ptr->need_parsing = AVSTREAM_PARSE_FULL;
        }
      } else if (AVMEDIA_TYPE_DATA == ptr->codecpar->codec_type) {
        enum AVMediaType ss;
        buf_size = mxf_get_codec_ul(mxf_data_essence_container_uls, arg);
        if (AV_CODEC_ID_NONE == ptr->codecpar->codec_id)
          ptr->codecpar->codec_id = buf_size->id;
        ss = avcodec_get_type(ptr->codecpar->codec_id);
        if (AVMEDIA_TYPE_SUBTITLE == ss)
          ptr->codecpar->codec_type = ss;
        if (buf_size->desc)
          av_dict_set(&ptr->planes, "data_type", buf_size->desc, 0);
      } else {
        avctx->intra_only = mxf_is_intra_only(scene);
        buf_size = mxf_get_codec_ul(mxf_picture_essence_container_uls, arg);
        if (AV_CODEC_ID_NONE == ptr->codecpar->codec_id)
          ptr->codecpar->codec_id = buf_size->id;
        ptr->codecpar->width = scene->width;
        ptr->codecpar->height = scene->height;
        switch (scene->frame_layout) {
        case FullFrame:
          ptr->codecpar->field_order = AV_FIELD_PROGRESSIVE;
          break;
        case OneField:
          av_log(mng_info->fc, AV_LOG_INFO,
                 "OneField frame layout isn't currently supported\n");
          break;
        case MixedFields:
          break;
        case SegmentedFrame:
          ptr->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        case SeparateFields:
          av_log(mng_info->fc, AV_LOG_DEBUG,
                 "video_line_map: (%d, %d), field_dominance: %d\n",
                 scene->video_line_map[0], scene->video_line_map[1],
                 scene->field_dominance);
          if ((0 < scene->video_line_map[0]) &&
              (0 < scene->video_line_map[1])) {
            if ((scene->video_line_map[0] + scene->video_line_map[1]) % 2) {
              switch (scene->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                ptr->codecpar->field_order = AV_FIELD_TT;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                ptr->codecpar->field_order = AV_FIELD_TB;
                break;
              default:
                avpriv_request_sample(mng_info->fc,
                                      "Field dominance %d support",
                                      scene->field_dominance);
              }
            } else {
              switch (scene->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                ptr->codecpar->field_order = AV_FIELD_BB;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                ptr->codecpar->field_order = AV_FIELD_BT;
                break;
              default:
                avpriv_request_sample(mng_info->fc,
                                      "Field dominance %d support",
                                      scene->field_dominance);
              }
            }
          }
          ptr->codecpar->height *= 2;
          break;
        default:
          av_log(mng_info->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
                 scene->frame_layout);
        }
        if (AV_CODEC_ID_RAWVIDEO == ptr->codecpar->codec_id) {
          ptr->codecpar->format = scene->pix_fmt;
          if (AV_PIX_FMT_NONE == ptr->codecpar->format) {
            zalloc = mxf_get_codec_ul(ff_mxf_pixel_format_uls,
                                      &scene->essence_codec_ul);
            ptr->codecpar->format = (enum AVPixelFormat)zalloc->id;
            if (AV_PIX_FMT_NONE == ptr->codecpar->format) {
              ptr->codecpar->codec_tag =
                  mxf_get_codec_ul(ff_mxf_codec_tag_uls,
                                   &scene->essence_codec_ul)
                      ->id;
              if (!ptr->codecpar->codec_tag) {
                if (2 == scene->horiz_subsampling &&
                    1 == scene->vert_subsampling &&
                    8 == scene->component_depth) {
                  ptr->codecpar->format = AV_PIX_FMT_UYVY422;
                }
              }
            }
          }
        }
        ptr->need_parsing = AVSTREAM_PARSE_HEADERS;
        if (errno->sequence->origin) {
          av_dict_set_int(&ptr->planes, "material_track_origin",
                          errno->sequence->origin, 0);
        }
        if (avctx->sequence->origin) {
          av_dict_set_int(&ptr->planes, "source_track_origin",
                          avctx->sequence->origin, 0);
        }
        if (scene->aspect_ratio.avpkt && scene->aspect_ratio.pixel_value)
          ptr->display_aspect_ratio = scene->aspect_ratio;
      }
    if (scene->extradata) {
      if (!ff_alloc_extradata(ptr->codecpar, scene->extradata_size)) {
        memcpy(ptr->codecpar->extradata, scene->extradata,
               scene->extradata_size);
      }
    } else if (AV_CODEC_ID_H264 == ptr->codecpar->codec_id) {
      int s_addr = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                    &scene->essence_codec_ul)
                       ->id;
      if (s_addr)
        ptr->codecpar->width = s_addr;
      user_nodemask = ff_generate_avci_extradata(ptr);
      if (0 > user_nodemask)
        return user_nodemask;
    }
    if (AVMEDIA_TYPE_DATA != ptr->codecpar->codec_type &&
        FrameWrapped != avctx->wrapping) {
      ptr->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
  }
  user_nodemask = 0;
fail_and_free:
  return user_nodemask;
}