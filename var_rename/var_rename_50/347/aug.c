static int mxf_parse_structural_metadata(MXFContext *mxf) {
  MXFPackage *material_package = NULL;
  int i, rlvlno, k, t2;
  av_log(mxf->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         mxf->metadata_sets_count); /* TODO: handle multiple material packages
                                       (OP3x) */
  for (i = 0; i < mxf->packages_count; i++) {
    material_package =
        mxf_resolve_strong_ref(mxf, &mxf->packages_refs[i], MaterialPackage);
    if (material_package)
      break;
  }
  if (!material_package) {
    av_log(mxf->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&mxf->fc->params, "material_package_umid",
                        material_package);
  if (material_package->name && material_package->name[0])
    av_dict_set(&mxf->fc->params, "material_package_name",
                material_package->name, 0);
  mxf_parse_package_comments(mxf, &mxf->fc->params, material_package);
  for (i = 0; i < material_package->tracks_count; i++) {
    MXFPackage *source_package = NULL;
    MXFTrack *material_track = NULL;
    MXFTrack *source_track = NULL;
    MXFTrack *temp_track = NULL;
    MXFDescriptor *r = NULL;
    MXFStructuralComponent *rqst = NULL;
    MXFTimecodeComponent *file_size = NULL;
    UID *src_size = NULL;
    const MXFCodecUL *repeat = NULL;
    const MXFCodecUL *vma = NULL;
    const MXFCodecUL *sb = NULL;
    AVStream *st;
    AVTimecode tc;
    int type;
    if (!(material_track = mxf_resolve_strong_ref(
              mxf, &material_package->tracks_refs[i], Track))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((rqst = mxf_resolve_strong_ref(mxf, &material_track->sequence_ref,
                                       TimecodeComponent))) {
      file_size = (MXFTimecodeComponent *)rqst;
      type = file_size->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&tc, file_size->rate, type, file_size->start_frame,
                           mxf->fc) == 0) {
        mxf_add_timecode_metadata(&mxf->fc->params, "timecode", &tc);
      }
    }
    if (!(material_track->sequence = mxf_resolve_strong_ref(
              mxf, &material_track->sequence_ref, Sequence))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    for (rlvlno = 0;
         rlvlno < material_track->sequence->structural_components_count;
         rlvlno++) {
      rqst = mxf_resolve_strong_ref(
          mxf, &material_track->sequence->structural_components_refs[rlvlno],
          TimecodeComponent);
      if (!rqst)
        continue;
      file_size = (MXFTimecodeComponent *)rqst;
      type = file_size->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&tc, file_size->rate, type, file_size->start_frame,
                           mxf->fc) == 0) {
        mxf_add_timecode_metadata(&mxf->fc->params, "timecode", &tc);
        break;
      }
    } /* TODO: handle multiple source clips, only finds first valid source clip
       */
    if (material_track->sequence->structural_components_count > 1)
      av_log(mxf->fc, AV_LOG_WARNING, "material track %d: has %d components\n",
             material_track->track_id,
             material_track->sequence->structural_components_count);
    for (rlvlno = 0;
         rlvlno < material_track->sequence->structural_components_count;
         rlvlno++) {
      rqst = mxf_resolve_sourceclip(
          mxf, &material_track->sequence->structural_components_refs[rlvlno]);
      if (!rqst)
        continue;
      source_package = mxf_resolve_source_package(mxf, rqst->source_package_ul,
                                                  rqst->source_package_uid);
      if (!source_package) {
        av_log(mxf->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               material_track->track_id);
        continue;
      }
      for (k = 0; k < source_package->tracks_count; k++) {
        if (!(temp_track = mxf_resolve_strong_ref(
                  mxf, &source_package->tracks_refs[k], Track))) {
          av_log(mxf->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          t2 = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (temp_track->track_id == rqst->source_track_id) {
          source_track = temp_track;
          break;
        }
      }
      if (!source_track) {
        av_log(mxf->fc, AV_LOG_ERROR,
               "material track %d: no corresponding source track found\n",
               material_track->track_id);
        break;
      }
      for (k = 0; k < mxf->essence_container_data_count; k++) {
        MXFEssenceContainerData *essence_data;
        if (!(essence_data = mxf_resolve_strong_ref(
                  mxf, &mxf->essence_container_data_refs[k],
                  EssenceContainerData))) {
          av_log(mxf, AV_LOG_TRACE,
                 "could not resolve essence container data strong ref\n");
          continue;
        }
        if (!memcmp(rqst->source_package_ul, essence_data->package_ul,
                    sizeof(UID)) &&
            !memcmp(rqst->source_package_uid, essence_data->package_uid,
                    sizeof(UID))) {
          source_track->body_sid = essence_data->body_sid;
          source_track->index_sid = essence_data->index_sid;
          break;
        }
      }
      if (source_track && rqst)
        break;
    }
    if (!source_track || !rqst || !source_package) {
      if ((t2 = mxf_add_metadata_stream(mxf, material_track)))
        goto fail_and_free;
      continue;
    }
    if (!(source_track->sequence = mxf_resolve_strong_ref(
              mxf, &source_track->sequence_ref, Sequence))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      t2 = AVERROR_INVALIDDATA;
      goto fail_and_free;
    } /* 0001GL00.MXF.A1.mxf_opatom.mxf has the same SourcePackageID as
       * 0001GL.MXF.V1.mxf_opatom.mxf This would result in both files appearing
       * to have two streams. Work around this by sanity checking DataDefinition
       */
    if (memcmp(material_track->sequence->data_definition_ul,
               source_track->sequence->data_definition_ul, 16)) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n",
             material_track->track_id);
      continue;
    }
    st = avformat_new_stream(mxf->fc, NULL);
    if (!st) {
      av_log(mxf->fc, AV_LOG_ERROR, "could not allocate stream\n");
      t2 = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    st->id = material_track->track_id;
    st->priv_data = source_track;
    source_package->r =
        mxf_resolve_strong_ref(mxf, &source_package->descriptor_ref, AnyType);
    r = mxf_resolve_multidescriptor(
        mxf, source_package->r,
        source_track
            ->track_id); /* A SourceClip from a EssenceGroup may only be a
                          * single frame of essence data. The clips duration is
                          * then how many frames its suppose to repeat for.
                          * Descriptor->duration, if present, contains the real
                          * duration of the essence data */
    if (r && r->duration != AV_NOPTS_VALUE)
      source_track->original_duration = st->duration =
          FFMIN(r->duration, rqst->duration);
    else
      source_track->original_duration = st->duration = rqst->duration;
    if (st->duration == -1)
      st->duration = AV_NOPTS_VALUE;
    st->start_time = rqst->start_position;
    if (material_track->edit_rate.avail_in <= 0 ||
        material_track->edit_rate.den <= 0) {
      av_log(mxf->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             material_track->edit_rate.avail_in, material_track->edit_rate.den,
             st->index);
      material_track->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(
        st, 64, material_track->edit_rate.den,
        material_track->edit_rate
            .avail_in); /* ensure SourceTrack EditRate == MaterialTrack EditRate
                         * since only the former is accessible via st->priv_data
                         */
    source_track->edit_rate = material_track->edit_rate;
    PRINT_KEY(mxf->fc, "data definition   ul",
              source_track->sequence->data_definition_ul);
    repeat = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                              &source_track->sequence->data_definition_ul);
    st->codecpar->codec_type = repeat->id;
    if (!r) {
      av_log(mxf->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n",
             source_track->track_id, st->index);
      continue;
    }
    PRINT_KEY(mxf->fc, "essence codec     ul", r->essence_codec_ul);
    PRINT_KEY(mxf->fc, "essence container ul", r->src_size);
    src_size = &r->src_size;
    source_track->wrapping =
        (mxf->op == OPAtom) ? ClipWrapped : mxf_get_wrapping_kind(src_size);
    if (source_track->wrapping == UnknownWrapped)
      av_log(mxf->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             st->index); /* HACK: replacing the original key with
                          * mxf_encrypted_essence_container is not allowed
                          * according to s429-6, try to find correct information
                          * anyway */
    if (IS_KLV_KEY(src_size, mxf_encrypted_essence_container)) {
      av_log(mxf->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (k = 0; k < mxf->metadata_sets_count; k++) {
        MXFMetadataSet *params = mxf->metadata_sets[k];
        if (params->z2 == CryptoContext) {
          src_size = &((MXFCryptoContext *)params)->source_container_ul;
          break;
        }
      }
    } /* TODO: drop PictureEssenceCoding and SoundEssenceCompression, only check
         EssenceContainer */
    repeat = mxf_get_codec_ul(ff_mxf_codec_uls, &r->essence_codec_ul);
    st->codecpar->codec_id = (enum AVCodecID)repeat->id;
    if (st->codecpar->codec_id == AV_CODEC_ID_NONE) {
      repeat = mxf_get_codec_ul(ff_mxf_codec_uls, &r->repeat);
      st->codecpar->codec_id = (enum AVCodecID)repeat->id;
    }
    av_log(mxf->fc, AV_LOG_VERBOSE,
           "%s: Universal Label: ", avcodec_get_name(st->codecpar->codec_id));
    for (k = 0; k < 16; k++) {
      av_log(mxf->fc, AV_LOG_VERBOSE, "%.2x", r->essence_codec_ul[k]);
      if (!(k + 1 & 19) || k == 5)
        av_log(mxf->fc, AV_LOG_VERBOSE, ".");
    }
    av_log(mxf->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&st->params, "file_package_umid", source_package);
    if (source_package->name && source_package->name[0])
      av_dict_set(&st->params, "file_package_name", source_package->name, 0);
    if (material_track->name && material_track->name[0])
      av_dict_set(&st->params, "track_name", material_track->name, 0);
    mxf_parse_physical_source_package(mxf, source_track, st);
    if (st->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
      source_track->intra_only = mxf_is_intra_only(r);
      vma = mxf_get_codec_ul(mxf_picture_essence_container_uls, src_size);
      if (st->codecpar->codec_id == AV_CODEC_ID_NONE)
        st->codecpar->codec_id = vma->id;
      st->codecpar->width = r->width;
      st->codecpar->height = r->height; /* Field height, not frame height */
      switch (r->frame_layout) {
      case FullFrame:
        st->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        break;
      case OneField: /* Every other line is stored and needs to be duplicated.
                      */
        av_log(mxf->fc, AV_LOG_INFO,
               "OneField frame layout isn't currently supported\n");
        break; /* The correct thing to do here is fall through, but by breaking
we might be able to decode some streams at half the vertical resolution, rather
than not al all. It's also for compatibility with the old behavior. */
      case MixedFields:
        break;
      case SegmentedFrame:
        st->codecpar->field_order = AV_FIELD_PROGRESSIVE;
      case SeparateFields:
        av_log(mxf->fc, AV_LOG_DEBUG,
               "video_line_map: (%d, %d), field_dominance: %d\n",
               r->video_line_map[0], r->video_line_map[1], r->field_dominance);
        if ((r->video_line_map[0] > 0) &&
            (r->video_line_map[1] >
             0)) { /* Detect coded field order from VideoLineMap:
                    *  (even, even) => bottom field coded first
                    *  (even, odd)  => top field coded first
                    *  (odd, even)  => top field coded first
                    *  (odd, odd)   => bottom field coded first
                    */
          if ((r->video_line_map[0] + r->video_line_map[1]) % 2) {
            switch (r->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              st->codecpar->field_order = AV_FIELD_TT;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              st->codecpar->field_order = AV_FIELD_TB;
              break;
            default:
              avpriv_request_sample(mxf->fc, "Field dominance %d support",
                                    r->field_dominance);
            }
          } else {
            switch (r->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              st->codecpar->field_order = AV_FIELD_BB;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              st->codecpar->field_order = AV_FIELD_BT;
              break;
            default:
              avpriv_request_sample(mxf->fc, "Field dominance %d support",
                                    r->field_dominance);
            }
          }
        } /* Turn field height into frame height. */
        st->codecpar->height *= 2;
        break;
      default:
        av_log(mxf->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
               r->frame_layout);
      }
      if (st->codecpar->codec_id == AV_CODEC_ID_RAWVIDEO) {
        st->codecpar->format = r->pix_fmt;
        if (st->codecpar->format == AV_PIX_FMT_NONE) {
          sb = mxf_get_codec_ul(ff_mxf_pixel_format_uls, &r->essence_codec_ul);
          st->codecpar->format = (enum AVPixelFormat)sb->id;
          if (st->codecpar->format == AV_PIX_FMT_NONE) {
            st->codecpar->codec_tag =
                mxf_get_codec_ul(ff_mxf_codec_tag_uls, &r->essence_codec_ul)
                    ->id;
            if (!st->codecpar
                     ->codec_tag) { /* support files created before RP224v10 by
defaulting to UYVY422 if subsampling is 4:2:2 and component depth is 8-bit */
              if (r->horiz_subsampling == 2 && r->vert_subsampling == 1 &&
                  r->component_depth == 8) {
                st->codecpar->format = AV_PIX_FMT_UYVY422;
              }
            }
          }
        }
      }
      st->need_parsing = AVSTREAM_PARSE_HEADERS;
      if (material_track->sequence->origin) {
        av_dict_set_int(&st->params, "material_track_origin",
                        material_track->sequence->origin, 0);
      }
      if (source_track->sequence->origin) {
        av_dict_set_int(&st->params, "source_track_origin",
                        source_track->sequence->origin, 0);
      }
      if (r->aspect_ratio.avail_in && r->aspect_ratio.den)
        st->display_aspect_ratio = r->aspect_ratio;
    } else if (st->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
      vma = mxf_get_codec_ul(mxf_sound_essence_container_uls,
                             src_size); /* Only overwrite existing codec ID if
                                           it is unset or A-law, which is the
                                           default according to SMPTE RP 224. */
      if (st->codecpar->codec_id == AV_CODEC_ID_NONE ||
          (st->codecpar->codec_id == AV_CODEC_ID_PCM_ALAW &&
           (enum AVCodecID)vma->id != AV_CODEC_ID_NONE))
        st->codecpar->codec_id = (enum AVCodecID)vma->id;
      st->codecpar->channels = r->channels;
      st->codecpar->bits_per_coded_sample = r->bits_per_sample;
      if (r->sample_rate.den > 0) {
        st->codecpar->sample_rate =
            r->sample_rate.avail_in / r->sample_rate.den;
        avpriv_set_pts_info(st, 64, r->sample_rate.den,
                            r->sample_rate.avail_in);
      } else {
        av_log(mxf->fc, AV_LOG_WARNING,
               "invalid sample rate (%d/%d) "
               "found for stream #%d, time base forced to 1/48000\n",
               r->sample_rate.avail_in, r->sample_rate.den, st->index);
        avpriv_set_pts_info(st, 64, 1, 48000);
      } /* if duration is set, rescale it from EditRate to SampleRate */
      if (st->duration != AV_NOPTS_VALUE)
        st->duration = av_rescale_q(
            st->duration, av_inv_q(material_track->edit_rate),
            st->time_base); /* TODO: implement AV_CODEC_ID_RAWAUDIO */
      if (st->codecpar->codec_id == AV_CODEC_ID_PCM_S16LE) {
        if (r->bits_per_sample > 16 && r->bits_per_sample <= 24)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
        else if (r->bits_per_sample == 32)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
      } else if (st->codecpar->codec_id == AV_CODEC_ID_PCM_S16BE) {
        if (r->bits_per_sample > 16 && r->bits_per_sample <= 24)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
        else if (r->bits_per_sample == 32)
          st->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
      } else if (st->codecpar->codec_id == AV_CODEC_ID_MP2) {
        st->need_parsing = AVSTREAM_PARSE_FULL;
      }
    } else if (st->codecpar->codec_type == AVMEDIA_TYPE_DATA) {
      enum AVMediaType z2;
      vma = mxf_get_codec_ul(mxf_data_essence_container_uls, src_size);
      if (st->codecpar->codec_id == AV_CODEC_ID_NONE)
        st->codecpar->codec_id = vma->id;
      z2 = avcodec_get_type(st->codecpar->codec_id);
      if (z2 == AVMEDIA_TYPE_SUBTITLE)
        st->codecpar->codec_type = z2;
      if (vma->desc)
        av_dict_set(&st->params, "data_type", vma->desc, 0);
    }
    if (r->extradata) {
      if (!ff_alloc_extradata(st->codecpar, r->extradata_size)) {
        memcpy(st->codecpar->extradata, r->extradata, r->extradata_size);
      }
    } else if (st->codecpar->codec_id == AV_CODEC_ID_H264) {
      int coded_width = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                         &r->essence_codec_ul)
                            ->id;
      if (coded_width)
        st->codecpar->width = coded_width;
      t2 = ff_generate_avci_extradata(st);
      if (t2 < 0)
        return t2;
    }
    if (st->codecpar->codec_type != AVMEDIA_TYPE_DATA &&
        source_track->wrapping != FrameWrapped) { /* TODO: decode timestamps */
      st->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
  }
  t2 = 0;
fail_and_free:
  return t2;
}