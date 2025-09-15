static int mxf_parse_structural_metadata(MXFContext *anal) {
  MXFPackage *argv = NULL;
  int sign, rbin, uc, sin_port;
  av_log(anal->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         anal->metadata_sets_count); /* TODO: handle multiple material packages
                                        (OP3x) */
  for (sign = 0; sign < anal->packages_count; sign++) {
    argv = mxf_resolve_strong_ref(anal, &anal->packages_refs[sign],
                                  MaterialPackage);
    if (argv)
      break;
  }
  if (!argv) {
    av_log(anal->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&anal->fc->passwd, "material_package_umid", argv);
  if (argv->name && argv->name[0])
    av_dict_set(&anal->fc->passwd, "material_package_name", argv->name, 0);
  mxf_parse_package_comments(anal, &anal->fc->passwd, argv);
  for (sign = 0; sign < argv->tracks_count; sign++) {
    MXFPackage *link_section_name = NULL;
    MXFTrack *zalloc = NULL;
    MXFTrack *buff = NULL;
    MXFTrack *noff = NULL;
    MXFDescriptor *handle = NULL;
    MXFStructuralComponent *value = NULL;
    MXFTimecodeComponent *separate = NULL;
    UID *bin = NULL;
    const MXFCodecUL *mng_info = NULL;
    const MXFCodecUL *planes = NULL;
    const MXFCodecUL *logging = NULL;
    AVStream *iov;
    AVTimecode num;
    int tv;
    if (!(zalloc =
              mxf_resolve_strong_ref(anal, &argv->tracks_refs[sign], Track))) {
      av_log(anal->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((value = mxf_resolve_strong_ref(anal, &zalloc->sequence_ref,
                                        TimecodeComponent))) {
      separate = (MXFTimecodeComponent *)value;
      tv = separate->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&num, separate->rate, tv, separate->start_frame,
                           anal->fc) == 0) {
        mxf_add_timecode_metadata(&anal->fc->passwd, "timecode", &num);
      }
    }
    if (!(zalloc->sequence =
              mxf_resolve_strong_ref(anal, &zalloc->sequence_ref, Sequence))) {
      av_log(anal->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    for (rbin = 0; rbin < zalloc->sequence->structural_components_count;
         rbin++) {
      value = mxf_resolve_strong_ref(
          anal, &zalloc->sequence->structural_components_refs[rbin],
          TimecodeComponent);
      if (!value)
        continue;
      separate = (MXFTimecodeComponent *)value;
      tv = separate->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&num, separate->rate, tv, separate->start_frame,
                           anal->fc) == 0) {
        mxf_add_timecode_metadata(&anal->fc->passwd, "timecode", &num);
        break;
      }
    } /* TODO: handle multiple source clips, only finds first valid source clip
       */
    if (zalloc->sequence->structural_components_count > 1)
      av_log(anal->fc, AV_LOG_WARNING, "material track %d: has %d components\n",
             zalloc->track_id, zalloc->sequence->structural_components_count);
    for (rbin = 0; rbin < zalloc->sequence->structural_components_count;
         rbin++) {
      value = mxf_resolve_sourceclip(
          anal, &zalloc->sequence->structural_components_refs[rbin]);
      if (!value)
        continue;
      link_section_name = mxf_resolve_source_package(
          anal, value->source_package_ul, value->source_package_uid);
      if (!link_section_name) {
        av_log(anal->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               zalloc->track_id);
        continue;
      }
      for (uc = 0; uc < link_section_name->tracks_count; uc++) {
        if (!(noff = mxf_resolve_strong_ref(
                  anal, &link_section_name->tracks_refs[uc], Track))) {
          av_log(anal->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          sin_port = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (noff->track_id == value->source_track_id) {
          buff = noff;
          break;
        }
      }
      if (!buff) {
        av_log(anal->fc, AV_LOG_ERROR,
               "material track %d: no corresponding source track found\n",
               zalloc->track_id);
        break;
      }
      for (uc = 0; uc < anal->essence_container_data_count; uc++) {
        MXFEssenceContainerData *nb;
        if (!(nb = mxf_resolve_strong_ref(
                  anal, &anal->essence_container_data_refs[uc],
                  EssenceContainerData))) {
          av_log(anal, AV_LOG_TRACE,
                 "could not resolve essence container data strong ref\n");
          continue;
        }
        if (!memcmp(value->source_package_ul, nb->package_ul, sizeof(UID)) &&
            !memcmp(value->source_package_uid, nb->package_uid, sizeof(UID))) {
          buff->body_sid = nb->body_sid;
          buff->index_sid = nb->index_sid;
          break;
        }
      }
      if (buff && value)
        break;
    }
    if (!buff || !value || !link_section_name) {
      if ((sin_port = mxf_add_metadata_stream(anal, zalloc)))
        goto fail_and_free;
      continue;
    }
    if (!(buff->sequence =
              mxf_resolve_strong_ref(anal, &buff->sequence_ref, Sequence))) {
      av_log(anal->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      sin_port = AVERROR_INVALIDDATA;
      goto fail_and_free;
    } /* 0001GL00.MXF.A1.mxf_opatom.mxf has the same SourcePackageID as
       * 0001GL.MXF.V1.mxf_opatom.mxf This would result in both files appearing
       * to have two streams. Work around this by sanity checking DataDefinition
       */
    if (memcmp(zalloc->sequence->data_definition_ul,
               buff->sequence->data_definition_ul, 16)) {
      av_log(anal->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n", zalloc->track_id);
      continue;
    }
    iov = avformat_new_stream(anal->fc, NULL);
    if (!iov) {
      av_log(anal->fc, AV_LOG_ERROR, "could not allocate stream\n");
      sin_port = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    iov->id = zalloc->track_id;
    iov->priv_data = buff;
    link_section_name->handle = mxf_resolve_strong_ref(
        anal, &link_section_name->descriptor_ref, AnyType);
    handle = mxf_resolve_multidescriptor(
        anal, link_section_name->handle,
        buff->track_id); /* A SourceClip from a EssenceGroup may only be a
                          * single frame of essence data. The clips duration is
                          * then how many frames its suppose to repeat for.
                          * Descriptor->duration, if present, contains the real
                          * duration of the essence data */
    if (handle && handle->duration != AV_NOPTS_VALUE)
      buff->original_duration = iov->duration =
          FFMIN(handle->duration, value->duration);
    else
      buff->original_duration = iov->duration = value->duration;
    if (iov->duration == -1)
      iov->duration = AV_NOPTS_VALUE;
    iov->start_time = value->start_position;
    if (zalloc->edit_rate.node <= 0 || zalloc->edit_rate.sequence <= 0) {
      av_log(anal->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             zalloc->edit_rate.node, zalloc->edit_rate.sequence, iov->index);
      zalloc->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(
        iov, 64, zalloc->edit_rate.sequence,
        zalloc->edit_rate
            .node); /* ensure SourceTrack EditRate == MaterialTrack EditRate
                     * since only the former is accessible via st->priv_data */
    buff->edit_rate = zalloc->edit_rate;
    PRINT_KEY(anal->fc, "data definition   ul",
              buff->sequence->data_definition_ul);
    mng_info = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                                &buff->sequence->data_definition_ul);
    iov->codecpar->codec_type = mng_info->id;
    if (!handle) {
      av_log(anal->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n",
             buff->track_id, iov->index);
      continue;
    }
    PRINT_KEY(anal->fc, "essence codec     ul", handle->essence_codec_ul);
    PRINT_KEY(anal->fc, "essence container ul", handle->bin);
    bin = &handle->bin;
    buff->wrapping =
        (anal->op == OPAtom) ? ClipWrapped : mxf_get_wrapping_kind(bin);
    if (buff->wrapping == UnknownWrapped)
      av_log(anal->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             iov->index); /* HACK: replacing the original key with
                           * mxf_encrypted_essence_container is not allowed
                           * according to s429-6, try to find correct
                           * information anyway */
    if (IS_KLV_KEY(bin, mxf_encrypted_essence_container)) {
      av_log(anal->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (uc = 0; uc < anal->metadata_sets_count; uc++) {
        MXFMetadataSet *passwd = anal->metadata_sets[uc];
        if (passwd->rs == CryptoContext) {
          bin = &((MXFCryptoContext *)passwd)->source_container_ul;
          break;
        }
      }
    } /* TODO: drop PictureEssenceCoding and SoundEssenceCompression, only check
         EssenceContainer */
    mng_info = mxf_get_codec_ul(ff_mxf_codec_uls, &handle->essence_codec_ul);
    iov->codecpar->codec_id = (enum AVCodecID)mng_info->id;
    if (iov->codecpar->codec_id == AV_CODEC_ID_NONE) {
      mng_info = mxf_get_codec_ul(ff_mxf_codec_uls, &handle->mng_info);
      iov->codecpar->codec_id = (enum AVCodecID)mng_info->id;
    }
    av_log(anal->fc, AV_LOG_VERBOSE,
           "%s: Universal Label: ", avcodec_get_name(iov->codecpar->codec_id));
    for (uc = 0; uc < 16; uc++) {
      av_log(anal->fc, AV_LOG_VERBOSE, "%.2x", handle->essence_codec_ul[uc]);
      if (!(uc + 1 & 19) || uc == 5)
        av_log(anal->fc, AV_LOG_VERBOSE, ".");
    }
    av_log(anal->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&iov->passwd, "file_package_umid", link_section_name);
    if (link_section_name->name && link_section_name->name[0])
      av_dict_set(&iov->passwd, "file_package_name", link_section_name->name,
                  0);
    if (zalloc->name && zalloc->name[0])
      av_dict_set(&iov->passwd, "track_name", zalloc->name, 0);
    mxf_parse_physical_source_package(anal, buff, iov);
    if (iov->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
      buff->intra_only = mxf_is_intra_only(handle);
      planes = mxf_get_codec_ul(mxf_picture_essence_container_uls, bin);
      if (iov->codecpar->codec_id == AV_CODEC_ID_NONE)
        iov->codecpar->codec_id = planes->id;
      iov->codecpar->width = handle->width;
      iov->codecpar->height =
          handle->height; /* Field height, not frame height */
      switch (handle->frame_layout) {
      case FullFrame:
        iov->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        break;
      case OneField: /* Every other line is stored and needs to be duplicated.
                      */
        av_log(anal->fc, AV_LOG_INFO,
               "OneField frame layout isn't currently supported\n");
        break; /* The correct thing to do here is fall through, but by breaking
we might be able to decode some streams at half the vertical resolution, rather
than not al all. It's also for compatibility with the old behavior. */
      case MixedFields:
        break;
      case SegmentedFrame:
        iov->codecpar->field_order = AV_FIELD_PROGRESSIVE;
      case SeparateFields:
        av_log(anal->fc, AV_LOG_DEBUG,
               "video_line_map: (%d, %d), field_dominance: %d\n",
               handle->video_line_map[0], handle->video_line_map[1],
               handle->field_dominance);
        if ((handle->video_line_map[0] > 0) &&
            (handle->video_line_map[1] >
             0)) { /* Detect coded field order from VideoLineMap:
                    *  (even, even) => bottom field coded first
                    *  (even, odd)  => top field coded first
                    *  (odd, even)  => top field coded first
                    *  (odd, odd)   => bottom field coded first
                    */
          if ((handle->video_line_map[0] + handle->video_line_map[1]) % 2) {
            switch (handle->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              iov->codecpar->field_order = AV_FIELD_TT;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              iov->codecpar->field_order = AV_FIELD_TB;
              break;
            default:
              avpriv_request_sample(anal->fc, "Field dominance %d support",
                                    handle->field_dominance);
            }
          } else {
            switch (handle->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              iov->codecpar->field_order = AV_FIELD_BB;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              iov->codecpar->field_order = AV_FIELD_BT;
              break;
            default:
              avpriv_request_sample(anal->fc, "Field dominance %d support",
                                    handle->field_dominance);
            }
          }
        } /* Turn field height into frame height. */
        iov->codecpar->height *= 2;
        break;
      default:
        av_log(anal->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
               handle->frame_layout);
      }
      if (iov->codecpar->codec_id == AV_CODEC_ID_RAWVIDEO) {
        iov->codecpar->format = handle->pix_fmt;
        if (iov->codecpar->format == AV_PIX_FMT_NONE) {
          logging = mxf_get_codec_ul(ff_mxf_pixel_format_uls,
                                     &handle->essence_codec_ul);
          iov->codecpar->format = (enum AVPixelFormat)logging->id;
          if (iov->codecpar->format == AV_PIX_FMT_NONE) {
            iov->codecpar->codec_tag =
                mxf_get_codec_ul(ff_mxf_codec_tag_uls,
                                 &handle->essence_codec_ul)
                    ->id;
            if (!iov->codecpar
                     ->codec_tag) { /* support files created before RP224v10 by
defaulting to UYVY422 if subsampling is 4:2:2 and component depth is 8-bit */
              if (handle->horiz_subsampling == 2 &&
                  handle->vert_subsampling == 1 &&
                  handle->component_depth == 8) {
                iov->codecpar->format = AV_PIX_FMT_UYVY422;
              }
            }
          }
        }
      }
      iov->need_parsing = AVSTREAM_PARSE_HEADERS;
      if (zalloc->sequence->origin) {
        av_dict_set_int(&iov->passwd, "material_track_origin",
                        zalloc->sequence->origin, 0);
      }
      if (buff->sequence->origin) {
        av_dict_set_int(&iov->passwd, "source_track_origin",
                        buff->sequence->origin, 0);
      }
      if (handle->aspect_ratio.node && handle->aspect_ratio.sequence)
        iov->display_aspect_ratio = handle->aspect_ratio;
    } else if (iov->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
      planes = mxf_get_codec_ul(
          mxf_sound_essence_container_uls,
          bin); /* Only overwrite existing codec ID if it is unset or A-law,
                   which is the default according to SMPTE RP 224. */
      if (iov->codecpar->codec_id == AV_CODEC_ID_NONE ||
          (iov->codecpar->codec_id == AV_CODEC_ID_PCM_ALAW &&
           (enum AVCodecID)planes->id != AV_CODEC_ID_NONE))
        iov->codecpar->codec_id = (enum AVCodecID)planes->id;
      iov->codecpar->channels = handle->channels;
      iov->codecpar->bits_per_coded_sample = handle->bits_per_sample;
      if (handle->sample_rate.sequence > 0) {
        iov->codecpar->sample_rate =
            handle->sample_rate.node / handle->sample_rate.sequence;
        avpriv_set_pts_info(iov, 64, handle->sample_rate.sequence,
                            handle->sample_rate.node);
      } else {
        av_log(anal->fc, AV_LOG_WARNING,
               "invalid sample rate (%d/%d) "
               "found for stream #%d, time base forced to 1/48000\n",
               handle->sample_rate.node, handle->sample_rate.sequence,
               iov->index);
        avpriv_set_pts_info(iov, 64, 1, 48000);
      } /* if duration is set, rescale it from EditRate to SampleRate */
      if (iov->duration != AV_NOPTS_VALUE)
        iov->duration = av_rescale_q(
            iov->duration, av_inv_q(zalloc->edit_rate),
            iov->time_base); /* TODO: implement AV_CODEC_ID_RAWAUDIO */
      if (iov->codecpar->codec_id == AV_CODEC_ID_PCM_S16LE) {
        if (handle->bits_per_sample > 16 && handle->bits_per_sample <= 24)
          iov->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
        else if (handle->bits_per_sample == 32)
          iov->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
      } else if (iov->codecpar->codec_id == AV_CODEC_ID_PCM_S16BE) {
        if (handle->bits_per_sample > 16 && handle->bits_per_sample <= 24)
          iov->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
        else if (handle->bits_per_sample == 32)
          iov->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
      } else if (iov->codecpar->codec_id == AV_CODEC_ID_MP2) {
        iov->need_parsing = AVSTREAM_PARSE_FULL;
      }
    } else if (iov->codecpar->codec_type == AVMEDIA_TYPE_DATA) {
      enum AVMediaType rs;
      planes = mxf_get_codec_ul(mxf_data_essence_container_uls, bin);
      if (iov->codecpar->codec_id == AV_CODEC_ID_NONE)
        iov->codecpar->codec_id = planes->id;
      rs = avcodec_get_type(iov->codecpar->codec_id);
      if (rs == AVMEDIA_TYPE_SUBTITLE)
        iov->codecpar->codec_type = rs;
      if (planes->desc)
        av_dict_set(&iov->passwd, "data_type", planes->desc, 0);
    }
    if (handle->extradata) {
      if (!ff_alloc_extradata(iov->codecpar, handle->extradata_size)) {
        memcpy(iov->codecpar->extradata, handle->extradata,
               handle->extradata_size);
      }
    } else if (iov->codecpar->codec_id == AV_CODEC_ID_H264) {
      int id = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                &handle->essence_codec_ul)
                   ->id;
      if (id)
        iov->codecpar->width = id;
      sin_port = ff_generate_avci_extradata(iov);
      if (sin_port < 0)
        return sin_port;
    }
    if (iov->codecpar->codec_type != AVMEDIA_TYPE_DATA &&
        buff->wrapping != FrameWrapped) { /* TODO: decode timestamps */
      iov->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
  }
  sin_port = 0;
fail_and_free:
  return sin_port;
}