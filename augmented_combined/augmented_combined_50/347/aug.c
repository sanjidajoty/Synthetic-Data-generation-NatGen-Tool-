static int mxf_parse_structural_metadata(MXFContext *mxf) {
  MXFPackage *material_package = NULL;
  int i, dest, k, p_manager;
  av_log(mxf->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         mxf->metadata_sets_count);
  for (i = 0; mxf->packages_count > i; i++) {
    material_package =
        mxf_resolve_strong_ref(mxf, &mxf->packages_refs[i], MaterialPackage);
    if (material_package)
      break;
  }
  if (!material_package) {
    av_log(mxf->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&mxf->fc->metadata, "material_package_umid",
                        material_package);
  if (material_package->name && material_package->name[0])
    av_dict_set(&mxf->fc->metadata, "material_package_name",
                material_package->name, 0);
  mxf_parse_package_comments(mxf, &mxf->fc->metadata, material_package);
  for (i = 0; material_package->tracks_count > i; i++) {
    MXFPackage *out_len = NULL;
    MXFTrack *opcode = NULL;
    MXFTrack *source_track = NULL;
    MXFTrack *sc = NULL;
    MXFDescriptor *descriptor = NULL;
    MXFStructuralComponent *component = NULL;
    MXFTimecodeComponent *notification = NULL;
    UID *essence_container_ul = NULL;
    const MXFCodecUL *msg = NULL;
    const MXFCodecUL *next_image = NULL;
    const MXFCodecUL *prefix = NULL;
    AVStream *oldval;
    AVTimecode tc;
    int flags;
    if (!(opcode = mxf_resolve_strong_ref(
              mxf, &material_package->tracks_refs[i], Track))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((component = mxf_resolve_strong_ref(mxf, &opcode->sequence_ref,
                                            TimecodeComponent))) {
      notification = (MXFTimecodeComponent *)component;
      flags = 1 == notification->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&tc, notification->rate, flags,
                                notification->start_frame, mxf->fc)) {
        mxf_add_timecode_metadata(&mxf->fc->metadata, "timecode", &tc);
      }
    }
    if (!(opcode->sequence =
              mxf_resolve_strong_ref(mxf, &opcode->sequence_ref, Sequence))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    dest = 0;
    while (opcode->sequence->structural_components_count > dest) {
      component = mxf_resolve_strong_ref(
          mxf, &opcode->sequence->structural_components_refs[dest],
          TimecodeComponent);
      if (!component)
        continue;
      notification = (MXFTimecodeComponent *)component;
      flags = 1 == notification->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&tc, notification->rate, flags,
                                notification->start_frame, mxf->fc)) {
        mxf_add_timecode_metadata(&mxf->fc->metadata, "timecode", &tc);
        break;
      }
      dest++;
    }
    if (1 < opcode->sequence->structural_components_count)
      av_log(mxf->fc, AV_LOG_WARNING, "material track %d: has %d components\n",
             opcode->track_id, opcode->sequence->structural_components_count);
    dest = 0;
    while (opcode->sequence->structural_components_count > dest) {
      component = mxf_resolve_sourceclip(
          mxf, &opcode->sequence->structural_components_refs[dest]);
      if (!component)
        continue;
      out_len = mxf_resolve_source_package(mxf, component->source_package_ul,
                                           component->source_package_uid);
      if (!out_len) {
        av_log(mxf->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               opcode->track_id);
        continue;
      }
      for (k = 0; out_len->tracks_count > k; k++) {
        if (!(sc = mxf_resolve_strong_ref(mxf, &out_len->tracks_refs[k],
                                          Track))) {
          av_log(mxf->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          p_manager = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (sc->track_id == component->source_track_id) {
          source_track = sc;
          break;
        }
      }
      if (!source_track) {
        av_log(mxf->fc, AV_LOG_ERROR,
               "material track %d: no corresponding source track found\n",
               opcode->track_id);
        break;
      }
      for (k = 0; mxf->essence_container_data_count > k; k++) {
        MXFEssenceContainerData *iov;
        if (!(iov = mxf_resolve_strong_ref(mxf,
                                           &mxf->essence_container_data_refs[k],
                                           EssenceContainerData))) {
          av_log(mxf, AV_LOG_TRACE,
                 "could not resolve essence container data strong ref\n");
          continue;
        }
        if (!memcmp(component->source_package_ul, iov->package_ul,
                    sizeof(UID)) &&
            !memcmp(component->source_package_uid, iov->package_uid,
                    sizeof(UID))) {
          source_track->body_sid = iov->body_sid;
          source_track->index_sid = iov->index_sid;
          break;
        }
      }
      if (source_track && component)
        break;
      dest++;
    }
    if (!source_track || !component || !out_len) {
      if ((p_manager = mxf_add_metadata_stream(mxf, opcode)))
        goto fail_and_free;
      continue;
    }
    if (!(source_track->sequence = mxf_resolve_strong_ref(
              mxf, &source_track->sequence_ref, Sequence))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      p_manager = AVERROR_INVALIDDATA;
      goto fail_and_free;
    }
    if (memcmp(opcode->sequence->data_definition_ul,
               source_track->sequence->data_definition_ul, 16)) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n", opcode->track_id);
      continue;
    }
    oldval = avformat_new_stream(mxf->fc, NULL);
    if (!oldval) {
      av_log(mxf->fc, AV_LOG_ERROR, "could not allocate stream\n");
      p_manager = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    oldval->id = opcode->track_id;
    oldval->priv_data = source_track;
    out_len->descriptor =
        mxf_resolve_strong_ref(mxf, &out_len->descriptor_ref, AnyType);
    descriptor = mxf_resolve_multidescriptor(mxf, out_len->descriptor,
                                             source_track->track_id);
    if (descriptor && AV_NOPTS_VALUE != descriptor->duration)
      source_track->original_duration = oldval->duration =
          FFMIN(descriptor->duration, component->duration);
    else
      source_track->original_duration = oldval->duration = component->duration;
    if (-1 == oldval->duration)
      oldval->duration = AV_NOPTS_VALUE;
    oldval->start_time = component->start_position;
    if (0 >= opcode->edit_rate.num || 0 >= opcode->edit_rate.psd_info) {
      av_log(mxf->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             opcode->edit_rate.num, opcode->edit_rate.psd_info, oldval->index);
      opcode->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(oldval, 64, opcode->edit_rate.psd_info,
                        opcode->edit_rate.num);
    source_track->edit_rate = opcode->edit_rate;
    PRINT_KEY(mxf->fc, "data definition   ul",
              source_track->sequence->data_definition_ul);
    msg = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                           &source_track->sequence->data_definition_ul);
    oldval->codecpar->codec_type = msg->id;
    if (!descriptor) {
      av_log(mxf->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n",
             source_track->track_id, oldval->index);
      continue;
    }
    PRINT_KEY(mxf->fc, "essence codec     ul", descriptor->essence_codec_ul);
    PRINT_KEY(mxf->fc, "essence container ul",
              descriptor->essence_container_ul);
    essence_container_ul = &descriptor->essence_container_ul;
    source_track->wrapping = (OPAtom == mxf->op)
                                 ? ClipWrapped
                                 : mxf_get_wrapping_kind(essence_container_ul);
    if (UnknownWrapped == source_track->wrapping)
      av_log(mxf->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             oldval->index);
    if (IS_KLV_KEY(essence_container_ul, mxf_encrypted_essence_container)) {
      av_log(mxf->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (k = 0; mxf->metadata_sets_count > k; k++) {
        MXFMetadataSet *metadata = mxf->metadata_sets[k];
        if (metadata->infile == CryptoContext) {
          essence_container_ul =
              &((MXFCryptoContext *)metadata)->source_container_ul;
          break;
        }
      }
    }
    msg = mxf_get_codec_ul(ff_mxf_codec_uls, &descriptor->essence_codec_ul);
    oldval->codecpar->codec_id = (enum AVCodecID)msg->id;
    if (AV_CODEC_ID_NONE == oldval->codecpar->codec_id) {
      msg = mxf_get_codec_ul(ff_mxf_codec_uls, &descriptor->msg);
      oldval->codecpar->codec_id = (enum AVCodecID)msg->id;
    }
    av_log(mxf->fc, AV_LOG_VERBOSE, "%s: Universal Label: ",
           avcodec_get_name(oldval->codecpar->codec_id));
    k = 0;
    while (16 > k) {
      av_log(mxf->fc, AV_LOG_VERBOSE, "%.2x", descriptor->essence_codec_ul[k]);
      if (!(k + 1 & 19) || 5 == k)
        av_log(mxf->fc, AV_LOG_VERBOSE, ".");
      k++;
    }
    av_log(mxf->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&oldval->metadata, "file_package_umid", out_len);
    if (out_len->name && out_len->name[0])
      av_dict_set(&oldval->metadata, "file_package_name", out_len->name, 0);
    if (opcode->name && opcode->name[0])
      av_dict_set(&oldval->metadata, "track_name", opcode->name, 0);
    mxf_parse_physical_source_package(mxf, source_track, oldval);
    if (AVMEDIA_TYPE_VIDEO != oldval->codecpar->codec_type)
      if (AVMEDIA_TYPE_AUDIO == oldval->codecpar->codec_type) {
        next_image = mxf_get_codec_ul(mxf_sound_essence_container_uls,
                                      essence_container_ul);
        if (oldval->codecpar->codec_id == AV_CODEC_ID_NONE ||
            (oldval->codecpar->codec_id == AV_CODEC_ID_PCM_ALAW &&
             (enum AVCodecID)next_image->id != AV_CODEC_ID_NONE))
          oldval->codecpar->codec_id = (enum AVCodecID)next_image->id;
        oldval->codecpar->channels = descriptor->channels;
        oldval->codecpar->bits_per_coded_sample = descriptor->bits_per_sample;
        if (descriptor->sample_rate.psd_info > 0) {
          oldval->codecpar->sample_rate =
              descriptor->sample_rate.num / descriptor->sample_rate.psd_info;
          avpriv_set_pts_info(oldval, 64, descriptor->sample_rate.psd_info,
                              descriptor->sample_rate.num);
        } else {
          av_log(mxf->fc, AV_LOG_WARNING,
                 "invalid sample rate (%d/%d) "
                 "found for stream #%d, time base forced to 1/48000\n",
                 descriptor->sample_rate.num, descriptor->sample_rate.psd_info,
                 oldval->index);
          avpriv_set_pts_info(oldval, 64, 1, 48000);
        }
        if (oldval->duration != AV_NOPTS_VALUE)
          oldval->duration = av_rescale_q(
              oldval->duration, av_inv_q(opcode->edit_rate), oldval->time_base);
        if (oldval->codecpar->codec_id == AV_CODEC_ID_PCM_S16LE) {
          if (descriptor->bits_per_sample > 16 &&
              descriptor->bits_per_sample <= 24)
            oldval->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
          else if (descriptor->bits_per_sample == 32)
            oldval->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
        } else if (oldval->codecpar->codec_id == AV_CODEC_ID_PCM_S16BE) {
          if (descriptor->bits_per_sample > 16 &&
              descriptor->bits_per_sample <= 24)
            oldval->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
          else if (descriptor->bits_per_sample == 32)
            oldval->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
        } else if (oldval->codecpar->codec_id == AV_CODEC_ID_MP2) {
          oldval->need_parsing = AVSTREAM_PARSE_FULL;
        }
      } else if (oldval->codecpar->codec_type == AVMEDIA_TYPE_DATA) {
        enum AVMediaType infile;
        next_image = mxf_get_codec_ul(mxf_data_essence_container_uls,
                                      essence_container_ul);
        if (oldval->codecpar->codec_id == AV_CODEC_ID_NONE)
          oldval->codecpar->codec_id = next_image->id;
        infile = avcodec_get_type(oldval->codecpar->codec_id);
        if (infile == AVMEDIA_TYPE_SUBTITLE)
          oldval->codecpar->codec_type = infile;
        if (next_image->desc)
          av_dict_set(&oldval->metadata, "data_type", next_image->desc, 0);
      } else {
        source_track->intra_only = mxf_is_intra_only(descriptor);
        next_image = mxf_get_codec_ul(mxf_picture_essence_container_uls,
                                      essence_container_ul);
        if (AV_CODEC_ID_NONE == oldval->codecpar->codec_id)
          oldval->codecpar->codec_id = next_image->id;
        oldval->codecpar->width = descriptor->width;
        oldval->codecpar->height = descriptor->height;
        switch (descriptor->frame_layout) {
        case FullFrame:
          oldval->codecpar->field_order = AV_FIELD_PROGRESSIVE;
          break;
        case OneField:
          av_log(mxf->fc, AV_LOG_INFO,
                 "OneField frame layout isn't currently supported\n");
          break;
        case MixedFields:
          break;
        case SegmentedFrame:
          oldval->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        case SeparateFields:
          av_log(mxf->fc, AV_LOG_DEBUG,
                 "video_line_map: (%d, %d), field_dominance: %d\n",
                 descriptor->video_line_map[0], descriptor->video_line_map[1],
                 descriptor->field_dominance);
          if ((descriptor->video_line_map[0] > 0) &&
              (descriptor->video_line_map[1] > 0)) {
            if ((descriptor->video_line_map[0] +
                 descriptor->video_line_map[1]) %
                2) {
              switch (descriptor->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                oldval->codecpar->field_order = AV_FIELD_TT;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                oldval->codecpar->field_order = AV_FIELD_TB;
                break;
              default:
                avpriv_request_sample(mxf->fc, "Field dominance %d support",
                                      descriptor->field_dominance);
              }
            } else {
              switch (descriptor->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                oldval->codecpar->field_order = AV_FIELD_BB;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                oldval->codecpar->field_order = AV_FIELD_BT;
                break;
              default:
                avpriv_request_sample(mxf->fc, "Field dominance %d support",
                                      descriptor->field_dominance);
              }
            }
          }
          oldval->codecpar->height *= 2;
          break;
        default:
          av_log(mxf->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
                 descriptor->frame_layout);
        }
        if (AV_CODEC_ID_RAWVIDEO == oldval->codecpar->codec_id) {
          oldval->codecpar->format = descriptor->pix_fmt;
          if (oldval->codecpar->format == AV_PIX_FMT_NONE) {
            prefix = mxf_get_codec_ul(ff_mxf_pixel_format_uls,
                                      &descriptor->essence_codec_ul);
            oldval->codecpar->format = (enum AVPixelFormat)prefix->id;
            if (oldval->codecpar->format == AV_PIX_FMT_NONE) {
              oldval->codecpar->codec_tag =
                  mxf_get_codec_ul(ff_mxf_codec_tag_uls,
                                   &descriptor->essence_codec_ul)
                      ->id;
              if (!oldval->codecpar->codec_tag) {
                if (descriptor->horiz_subsampling == 2 &&
                    descriptor->vert_subsampling == 1 &&
                    descriptor->component_depth == 8) {
                  oldval->codecpar->format = AV_PIX_FMT_UYVY422;
                }
              }
            }
          }
        }
        oldval->need_parsing = AVSTREAM_PARSE_HEADERS;
        if (opcode->sequence->origin) {
          av_dict_set_int(&oldval->metadata, "material_track_origin",
                          opcode->sequence->origin, 0);
        }
        if (source_track->sequence->origin) {
          av_dict_set_int(&oldval->metadata, "source_track_origin",
                          source_track->sequence->origin, 0);
        }
        if (descriptor->aspect_ratio.num && descriptor->aspect_ratio.psd_info)
          oldval->display_aspect_ratio = descriptor->aspect_ratio;
      }
    if (descriptor->extradata) {
      if (!ff_alloc_extradata(oldval->codecpar, descriptor->extradata_size)) {
        memcpy(oldval->codecpar->extradata, descriptor->extradata,
               descriptor->extradata_size);
      }
    } else if (AV_CODEC_ID_H264 == oldval->codecpar->codec_id) {
      int coded_width = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                         &descriptor->essence_codec_ul)
                            ->id;
      if (coded_width)
        oldval->codecpar->width = coded_width;
      p_manager = ff_generate_avci_extradata(oldval);
      if (p_manager < 0)
        return p_manager;
    }
    if (AVMEDIA_TYPE_DATA != oldval->codecpar->codec_type &&
        FrameWrapped != source_track->wrapping) {
      oldval->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
  }
  p_manager = 0;
fail_and_free:
  return p_manager;
}