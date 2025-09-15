static int mxf_parse_structural_metadata(MXFContext *ic) {
  MXFPackage *threshold_view = NULL;
  int class_name, subtype, k, ret;
  av_log(ic->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         ic->metadata_sets_count); /* TODO: handle multiple material packages
                                      (OP3x) */
  for (class_name = 0; class_name < ic->packages_count; class_name++) {
    threshold_view = mxf_resolve_strong_ref(ic, &ic->packages_refs[class_name],
                                            MaterialPackage);
    if (threshold_view)
      break;
  }
  if (!threshold_view) {
    av_log(ic->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&ic->fc->sdb_parent, "material_package_umid",
                        threshold_view);
  if (threshold_view->name && threshold_view->name[0])
    av_dict_set(&ic->fc->sdb_parent, "material_package_name",
                threshold_view->name, 0);
  mxf_parse_package_comments(ic, &ic->fc->sdb_parent, threshold_view);
  for (class_name = 0; class_name < threshold_view->tracks_count;
       class_name++) {
    MXFPackage *source_package = NULL;
    MXFTrack *material_track = NULL;
    MXFTrack *source_track = NULL;
    MXFTrack *__user = NULL;
    MXFDescriptor *prog = NULL;
    MXFStructuralComponent *component = NULL;
    MXFTimecodeComponent *dummy = NULL;
    UID *essence_container_ul = NULL;
    const MXFCodecUL *f = NULL;
    const MXFCodecUL *unknown3 = NULL;
    const MXFCodecUL *retval = NULL;
    AVStream *st;
    AVTimecode config;
    int flags;
    if (!(material_track = mxf_resolve_strong_ref(
              ic, &threshold_view->tracks_refs[class_name], Track))) {
      av_log(ic->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((component = mxf_resolve_strong_ref(ic, &material_track->sequence_ref,
                                            TimecodeComponent))) {
      dummy = (MXFTimecodeComponent *)component;
      flags = dummy->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&config, dummy->rate, flags, dummy->start_frame,
                           ic->fc) == 0) {
        mxf_add_timecode_metadata(&ic->fc->sdb_parent, "timecode", &config);
      }
    }
    if (!(material_track->sequence = mxf_resolve_strong_ref(
              ic, &material_track->sequence_ref, Sequence))) {
      av_log(ic->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    for (subtype = 0;
         subtype < material_track->sequence->structural_components_count;
         subtype++) {
      component = mxf_resolve_strong_ref(
          ic, &material_track->sequence->structural_components_refs[subtype],
          TimecodeComponent);
      if (!component)
        continue;
      dummy = (MXFTimecodeComponent *)component;
      flags = dummy->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&config, dummy->rate, flags, dummy->start_frame,
                           ic->fc) == 0) {
        mxf_add_timecode_metadata(&ic->fc->sdb_parent, "timecode", &config);
        break;
      }
    } /* TODO: handle multiple source clips, only finds first valid source clip
       */
    if (material_track->sequence->structural_components_count > 1)
      av_log(ic->fc, AV_LOG_WARNING, "material track %d: has %d components\n",
             material_track->track_id,
             material_track->sequence->structural_components_count);
    for (subtype = 0;
         subtype < material_track->sequence->structural_components_count;
         subtype++) {
      component = mxf_resolve_sourceclip(
          ic, &material_track->sequence->structural_components_refs[subtype]);
      if (!component)
        continue;
      source_package = mxf_resolve_source_package(
          ic, component->source_package_ul, component->source_package_uid);
      if (!source_package) {
        av_log(ic->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               material_track->track_id);
        continue;
      }
      for (k = 0; k < source_package->tracks_count; k++) {
        if (!(__user = mxf_resolve_strong_ref(
                  ic, &source_package->tracks_refs[k], Track))) {
          av_log(ic->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          ret = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (__user->track_id == component->source_track_id) {
          source_track = __user;
          break;
        }
      }
      if (!source_track) {
        av_log(ic->fc, AV_LOG_ERROR,
               "material track %d: no corresponding source track found\n",
               material_track->track_id);
        break;
      }
      for (k = 0; k < ic->essence_container_data_count; k++) {
        MXFEssenceContainerData *essence_data;
        if (!(essence_data = mxf_resolve_strong_ref(
                  ic, &ic->essence_container_data_refs[k],
                  EssenceContainerData))) {
          av_log(ic->fc, AV_LOG_TRACE,
                 "could not resolve essence container data strong ref\n");
          continue;
        }
        if (!memcmp(component->source_package_ul, essence_data->package_ul,
                    sizeof(UID)) &&
            !memcmp(component->source_package_uid, essence_data->package_uid,
                    sizeof(UID))) {
          source_track->body_sid = essence_data->body_sid;
          source_track->index_sid = essence_data->index_sid;
          break;
        }
      }
      if (source_track && component)
        break;
    }
    if (!source_track || !component || !source_package) {
      if ((ret = mxf_add_metadata_stream(ic, material_track)))
        goto fail_and_free;
      continue;
    }
    if (!(source_track->sequence = mxf_resolve_strong_ref(
              ic, &source_track->sequence_ref, Sequence))) {
      av_log(ic->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      ret = AVERROR_INVALIDDATA;
      goto fail_and_free;
    } /* 0001GL00.MXF.A1.mxf_opatom.mxf has the same SourcePackageID as
       * 0001GL.MXF.V1.mxf_opatom.mxf This would result in both files appearing
       * to have two streams. Work around this by sanity checking DataDefinition
       */
    if (memcmp(material_track->sequence->data_definition_ul,
               source_track->sequence->data_definition_ul, 16)) {
      av_log(ic->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n",
             material_track->track_id);
      continue;
    }
    st = avformat_new_stream(ic->fc, NULL);
    if (!st) {
      av_log(ic->fc, AV_LOG_ERROR, "could not allocate stream\n");
      ret = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    st->id = material_track->track_id;
    st->priv_data = source_track;
    source_package->prog =
        mxf_resolve_strong_ref(ic, &source_package->descriptor_ref, AnyType);
    prog = mxf_resolve_multidescriptor(
        ic, source_package->prog,
        source_track
            ->track_id); /* A SourceClip from a EssenceGroup may only be a
                          * single frame of essence data. The clips duration is
                          * then how many frames its suppose to repeat for.
                          * Descriptor->duration, if present, contains the real
                          * duration of the essence data */
    if (prog && prog->duration != AV_NOPTS_VALUE)
      source_track->original_duration = st->duration =
          FFMIN(prog->duration, component->duration);
    else
      source_track->original_duration = st->duration = component->duration;
    if (st->duration == -1)
      st->duration = AV_NOPTS_VALUE;
    st->start_time = component->start_position;
    if (material_track->edit_rate.num <= 0 ||
        material_track->edit_rate.den <= 0) {
      av_log(ic->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             material_track->edit_rate.num, material_track->edit_rate.den,
             st->index);
      material_track->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(
        st, 64, material_track->edit_rate.den,
        material_track->edit_rate
            .num); /* ensure SourceTrack EditRate == MaterialTrack EditRate
                    * since only the former is accessible via st->priv_data */
    source_track->edit_rate = material_track->edit_rate;
    PRINT_KEY(ic->fc, "data definition   ul",
              source_track->sequence->data_definition_ul);
    f = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                         &source_track->sequence->data_definition_ul);
    st->codecpar->codec_type = f->id;
    if (!prog) {
      av_log(ic->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n",
             source_track->track_id, st->index);
      continue;
    }
    PRINT_KEY(ic->fc, "essence codec     ul", prog->essence_codec_ul);
    PRINT_KEY(ic->fc, "essence container ul", prog->essence_container_ul);
    essence_container_ul = &prog->essence_container_ul;
    source_track->wrapping = (ic->op == OPAtom)
                                 ? ClipWrapped
                                 : mxf_get_wrapping_kind(essence_container_ul);
    if (source_track->wrapping == UnknownWrapped)
      av_log(ic->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             st->index); /* HACK: replacing the original key with
                          * mxf_encrypted_essence_container is not allowed
                          * according to s429-6, try to find correct information
                          * anyway */
    if (IS_KLV_KEY(essence_container_ul, mxf_encrypted_essence_container)) {
      av_log(ic->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (k = 0; k < ic->metadata_sets_count; k++) {
        MXFMetadataSet *sdb_parent = ic->metadata_sets[k];
        if (sdb_parent->prclyrno == CryptoContext) {
          essence_container_ul =
              &((MXFCryptoContext *)sdb_parent)->source_container_ul;
          break;
        }
      }
    } /* TODO: drop PictureEssenceCoding and SoundEssenceCompression, only check
         EssenceContainer */
    f = mxf_get_codec_ul(ff_mxf_codec_uls, &prog->essence_codec_ul);
    st->codecpar->codec_id = (enum AVCodecID)f->id;
    if (st->codecpar->codec_id == AV_CODEC_ID_NONE) {
      f = mxf_get_codec_ul(ff_mxf_codec_uls, &prog->f);
      st->codecpar->codec_id = (enum AVCodecID)f->id;
    }
    av_log(ic->fc, AV_LOG_VERBOSE,
           "%s: Universal Label: ", avcodec_get_name(st->codecpar->codec_id));
    for (k = 0; k < 16; k++) {
      av_log(ic->fc, AV_LOG_VERBOSE, "%.2x", prog->essence_codec_ul[k]);
      if (!(k + 1 & 19) || k == 5)
        av_log(ic->fc, AV_LOG_VERBOSE, ".");
    }
    av_log(ic->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&st->sdb_parent, "file_package_umid", source_package);
    if (source_package->name && source_package->name[0])
      av_dict_set(&st->sdb_parent, "file_package_name", source_package->name,
                  0);
    if (material_track->name && material_track->name[0])
      av_dict_set(&st->sdb_parent, "track_name", material_track->name, 0);
    mxf_parse_physical_source_package(ic, source_track, st);
    if (st->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
      source_track->intra_only = mxf_is_intra_only(prog);
      unknown3 = mxf_get_codec_ul(mxf_picture_essence_container_uls,
                                  essence_container_ul);
      if (st->codecpar->codec_id == AV_CODEC_ID_NONE)
        st->codecpar->codec_id = unknown3->id;
      st->codecpar->width = prog->width;
      st->codecpar->height = prog->height; /* Field height, not frame height */
      switch (prog->frame_layout) {
      case FullFrame:
        st->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        break;
      case OneField: /* Every other line is stored and needs to be duplicated.
                      */
        av_log(ic->fc, AV_LOG_INFO,
               "OneField frame layout isn't currently supported\n");
        break; /* The correct thing to do here is fall through, but by breaking
we might be able to decode some streams at half the vertical resolution, rather
than not al all. It's also for compatibility with the old behavior. */
      case MixedFields:
        break;
      case SegmentedFrame:
        st->codecpar->field_order = AV_FIELD_PROGRESSIVE;
      case SeparateFields:
        av_log(ic->fc, AV_LOG_DEBUG,
               "video_line_map: (%d, %d), field_dominance: %d\n",
               prog->video_line_map[0], prog->video_line_map[1],
               prog->field_dominance);
        if ((prog->video_line_map[0] > 0) &&
            (prog->video_line_map[1] >
             0)) { /* Detect coded field order from VideoLineMap:
                    *  (even, even) => bottom field coded first
                    *  (even, odd)  => top field coded first
                    *  (odd, even)  => top field coded first
                    *  (odd, odd)   => bottom field coded first
                    */
          if ((prog->video_line_map[0] + prog->video_line_map[1]) % 2) {
            switch (prog->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              st->codecpar->field_order = AV_FIELD_TT;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              st->codecpar->field_order = AV_FIELD_TB;
              break;
            default:
              avpriv_request_sample(ic->fc, "Field dominance %d support",
                                    prog->field_dominance);
            }
          } else {
            switch (prog->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              st->codecpar->field_order = AV_FIELD_BB;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              st->codecpar->field_order = AV_FIELD_BT;
              break;
            default:
              avpriv_request_sample(ic->fc, "Field dominance %d support",
                                    prog->field_dominance);
            }
          }
        } /* Turn field height into frame height. */
        st->codecpar->height *= 2;
        break;
      default:
        av_log(ic->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
               prog->frame_layout);
      }
      if (st->codecpar->codec_id == AV_CODEC_ID_RAWVIDEO) {
        st->codecpar->format = prog->pix_fmt;
        if (st->codecpar->format == AV_PIX_FMT_NONE) {
          retval = mxf_get_codec_ul(ff_mxf_pixel_format_uls,
                                    &prog->essence_codec_ul);
          st->codecpar->format = (enum AVPixelFormat)retval->id;
          if (st->codecpar->format == AV_PIX_FMT_NONE) {
            st->codecpar->codec_tag =
                mxf_get_codec_ul(ff_mxf_codec_tag_uls, &prog->essence_codec_ul)
                    ->id;
            if (!st->codecpar
                     ->codec_tag) { /* support files created before RP224v10 by
defaulting to UYVY422 if subsampling is 4:2:2 and component depth is 8-bit */
              if (prog->horiz_subsampling == 2 && prog->vert_subsampling == 1 &&
                  prog->component_depth == 8) {
                st->codecpar->format = AV_PIX_FMT_UYVY422;
              }
            }
          }
        }
      }
      st->need_parsing = AVSTREAM_PARSE_HEADERS;
      if (material_track->sequence->origin) {
        av_dict_set_int(&st->sdb_parent, "material_track_origin",
                        material_track->sequence->origin, 0);
      }
      if (source_track->sequence->origin) {
        av_dict_set_int(&st->sdb_parent, "source_track_origin",
                        source_track->sequence->origin, 0);
      }
      if (prog->aspect_ratio.num && prog->aspect_ratio.den)
        st->display_aspect_ratio = prog->aspect_ratio;
    } else if (st->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
      unknown3 = mxf_get_codec_ul(
          mxf_sound_essence_container_uls,
          essence_container_ul); /* Only overwrite existing codec ID if it is
                                    unset or A-law, which is the default
                                    according to SMPTE RP 224. */
      if (st->codecpar->codec_id == AV_CODEC_ID_NONE ||
          (st->codecpar->codec_id == AV_CODEC_ID_PCM_ALAW &&
           (enum AVCodecID)unknown3->id != AV_CODEC_ID_NONE))
        st->codecpar->codec_id = (enum AVCodecID)unknown3->id;
      st->codecpar->channels = prog->channels;
      st->codecpar->bits_per_coded_sample = prog->bits_per_sample;
      if (prog->sample_rate.den > 0) {
        st->codecpar->sample_rate =
            prog->sample_rate.num / prog->sample_rate.den;
        avpriv_set_pts_info(st, 64, prog->sample_rate.den,
                            prog->sample_rate.num);
      } else {
        av_log(ic->fc, AV_LOG_WARNING,
               "invalid sample rate (%d/%d) "
               "found for stream #%d, time base forced to 1/48000\n",
               prog->sample_rate.num, prog->sample_rate.den, st->index);
        avpriv_set_pts_info(st, 64, 1, 48000);
      } /* if duration is set, rescale it from EditRate to SampleRate */
      if (st->duration != AV_NOPTS_VALUE)
        st->duration = av_rescale_q(
            st->duration, av_inv_q(material_track->edit_rate),
            st->time_base); /* TODO: implement AV_CODEC_ID_RAWAUDIO */
      if (st->codecpar->codec_id == AV_CODEC_ID_PCM_S16LE) {
        if (prog->bits_per_sample > 16 && prog->bits_per_sample <= 24)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
        else if (prog->bits_per_sample == 32)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
      } else if (st->codecpar->codec_id == AV_CODEC_ID_PCM_S16BE) {
        if (prog->bits_per_sample > 16 && prog->bits_per_sample <= 24)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
        else if (prog->bits_per_sample == 32)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
      } else if (st->codecpar->codec_id == AV_CODEC_ID_MP2) {
        st->need_parsing = AVSTREAM_PARSE_FULL;
      }
    } else if (st->codecpar->codec_type == AVMEDIA_TYPE_DATA) {
      enum AVMediaType prclyrno;
      unknown3 = mxf_get_codec_ul(mxf_data_essence_container_uls,
                                  essence_container_ul);
      if (st->codecpar->codec_id == AV_CODEC_ID_NONE)
        st->codecpar->codec_id = unknown3->id;
      prclyrno = avcodec_get_type(st->codecpar->codec_id);
      if (prclyrno == AVMEDIA_TYPE_SUBTITLE)
        st->codecpar->codec_type = prclyrno;
      if (unknown3->desc)
        av_dict_set(&st->sdb_parent, "data_type", unknown3->desc, 0);
    }
    if (prog->extradata) {
      if (!ff_alloc_extradata(st->codecpar, prog->extradata_size)) {
        memcpy(st->codecpar->extradata, prog->extradata, prog->extradata_size);
      }
    } else if (st->codecpar->codec_id == AV_CODEC_ID_H264) {
      int coded_width = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                         &prog->essence_codec_ul)
                            ->id;
      if (coded_width)
        st->codecpar->width = coded_width;
      ret = ff_generate_avci_extradata(st);
      if (ret < 0)
        return ret;
    }
    if (st->codecpar->codec_type != AVMEDIA_TYPE_DATA &&
        source_track->wrapping != FrameWrapped) { /* TODO: decode timestamps */
      st->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
  }
  ret = 0;
fail_and_free:
  return ret;
}