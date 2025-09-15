static int mxf_parse_structural_metadata(MXFContext *host_call) {
  MXFPackage *namelen = NULL;
  int vda_name, block, rpx, csum;
  av_log(host_call->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         host_call->metadata_sets_count); /* TODO: handle multiple material
                                             packages (OP3x) */
  for (vda_name = 0; vda_name < host_call->packages_count; vda_name++) {
    namelen = mxf_resolve_strong_ref(
        host_call, &host_call->packages_refs[vda_name], MaterialPackage);
    if (namelen)
      break;
  }
  if (!namelen) {
    av_log(host_call->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&host_call->fc->position, "material_package_umid",
                        namelen);
  if (namelen->name && namelen->name[0])
    av_dict_set(&host_call->fc->position, "material_package_name",
                namelen->name, 0);
  mxf_parse_package_comments(host_call, &host_call->fc->position, namelen);
  for (vda_name = 0; vda_name < namelen->tracks_count; vda_name++) {
    MXFPackage *q = NULL;
    MXFTrack *stream = NULL;
    MXFTrack *sb = NULL;
    MXFTrack *protocol = NULL;
    MXFDescriptor *pool = NULL;
    MXFStructuralComponent *isum = NULL;
    MXFTimecodeComponent *mng_info = NULL;
    UID *max_value = NULL;
    const MXFCodecUL *regs = NULL;
    const MXFCodecUL *table_id = NULL;
    const MXFCodecUL *y = NULL;
    AVStream *sin_port;
    AVTimecode proc;
    int unknown4;
    if (!(stream = mxf_resolve_strong_ref(
              host_call, &namelen->tracks_refs[vda_name], Track))) {
      av_log(host_call->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((isum = mxf_resolve_strong_ref(host_call, &stream->sequence_ref,
                                       TimecodeComponent))) {
      mng_info = (MXFTimecodeComponent *)isum;
      unknown4 = mng_info->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&proc, mng_info->rate, unknown4,
                           mng_info->start_frame, host_call->fc) == 0) {
        mxf_add_timecode_metadata(&host_call->fc->position, "timecode", &proc);
      }
    }
    if (!(stream->sequence = mxf_resolve_strong_ref(
              host_call, &stream->sequence_ref, Sequence))) {
      av_log(host_call->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    for (block = 0; block < stream->sequence->structural_components_count;
         block++) {
      isum = mxf_resolve_strong_ref(
          host_call, &stream->sequence->structural_components_refs[block],
          TimecodeComponent);
      if (!isum)
        continue;
      mng_info = (MXFTimecodeComponent *)isum;
      unknown4 = mng_info->drop_frame == 1 ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (av_timecode_init(&proc, mng_info->rate, unknown4,
                           mng_info->start_frame, host_call->fc) == 0) {
        mxf_add_timecode_metadata(&host_call->fc->position, "timecode", &proc);
        break;
      }
    } /* TODO: handle multiple source clips, only finds first valid source clip
       */
    if (stream->sequence->structural_components_count > 1)
      av_log(host_call->fc, AV_LOG_WARNING,
             "material track %d: has %d components\n", stream->track_id,
             stream->sequence->structural_components_count);
    for (block = 0; block < stream->sequence->structural_components_count;
         block++) {
      isum = mxf_resolve_sourceclip(
          host_call, &stream->sequence->structural_components_refs[block]);
      if (!isum)
        continue;
      q = mxf_resolve_source_package(host_call, isum->source_package_ul,
                                     isum->source_package_uid);
      if (!q) {
        av_log(host_call->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               stream->track_id);
        continue;
      }
      for (rpx = 0; rpx < q->tracks_count; rpx++) {
        if (!(protocol = mxf_resolve_strong_ref(host_call, &q->tracks_refs[rpx],
                                                Track))) {
          av_log(host_call->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          csum = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (protocol->track_id == isum->source_track_id) {
          sb = protocol;
          break;
        }
      }
      if (!sb) {
        av_log(host_call->fc, AV_LOG_ERROR,
               "material track %d: no corresponding source track found\n",
               stream->track_id);
        break;
      }
      for (rpx = 0; rpx < host_call->essence_container_data_count; rpx++) {
        MXFEssenceContainerData *rqst;
        if (!(rqst = mxf_resolve_strong_ref(
                  host_call, &host_call->essence_container_data_refs[rpx],
                  EssenceContainerData))) {
          av_log(host_call->fc, AV_LOG_TRACE,
                 "could not resolve essence container data strong ref\n");
          continue;
        }
        if (!memcmp(isum->source_package_ul, rqst->package_ul, sizeof(UID)) &&
            !memcmp(isum->source_package_uid, rqst->package_uid, sizeof(UID))) {
          sb->body_sid = rqst->body_sid;
          sb->index_sid = rqst->index_sid;
          break;
        }
      }
      if (sb && isum)
        break;
    }
    if (!sb || !isum || !q) {
      if ((csum = mxf_add_metadata_stream(host_call, stream)))
        goto fail_and_free;
      continue;
    }
    if (!(sb->sequence =
              mxf_resolve_strong_ref(host_call, &sb->sequence_ref, Sequence))) {
      av_log(host_call->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      csum = AVERROR_INVALIDDATA;
      goto fail_and_free;
    } /* 0001GL00.MXF.A1.mxf_opatom.mxf has the same SourcePackageID as
       * 0001GL.MXF.V1.mxf_opatom.mxf This would result in both files appearing
       * to have two streams. Work around this by sanity checking DataDefinition
       */
    if (memcmp(stream->sequence->data_definition_ul,
               sb->sequence->data_definition_ul, 16)) {
      av_log(host_call->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n", stream->track_id);
      continue;
    }
    sin_port = avformat_new_stream(host_call->fc, NULL);
    if (!sin_port) {
      av_log(host_call->fc, AV_LOG_ERROR, "could not allocate stream\n");
      csum = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    sin_port->id = stream->track_id;
    sin_port->priv_data = sb;
    q->pool = mxf_resolve_strong_ref(host_call, &q->descriptor_ref, AnyType);
    pool = mxf_resolve_multidescriptor(
        host_call, q->pool,
        sb->track_id); /* A SourceClip from a EssenceGroup may only be a single
                        * frame of essence data. The clips duration is then how
                        * many frames its suppose to repeat for.
                        * Descriptor->duration, if present, contains the real
                        * duration of the essence data */
    if (pool && pool->duration != AV_NOPTS_VALUE)
      sb->original_duration = sin_port->duration =
          FFMIN(pool->duration, isum->duration);
    else
      sb->original_duration = sin_port->duration = isum->duration;
    if (sin_port->duration == -1)
      sin_port->duration = AV_NOPTS_VALUE;
    sin_port->start_time = isum->start_position;
    if (stream->edit_rate.ssize_t <= 0 || stream->edit_rate.maxval <= 0) {
      av_log(host_call->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             stream->edit_rate.ssize_t, stream->edit_rate.maxval,
             sin_port->index);
      stream->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(
        sin_port, 64, stream->edit_rate.maxval,
        stream->edit_rate.ssize_t); /* ensure SourceTrack EditRate ==
                                     * MaterialTrack EditRate since only the
                                     * former is accessible via st->priv_data */
    sb->edit_rate = stream->edit_rate;
    PRINT_KEY(host_call->fc, "data definition   ul",
              sb->sequence->data_definition_ul);
    regs = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                            &sb->sequence->data_definition_ul);
    sin_port->codecpar->codec_type = regs->id;
    if (!pool) {
      av_log(host_call->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n", sb->track_id,
             sin_port->index);
      continue;
    }
    PRINT_KEY(host_call->fc, "essence codec     ul", pool->essence_codec_ul);
    PRINT_KEY(host_call->fc, "essence container ul", pool->max_value);
    max_value = &pool->max_value;
    sb->wrapping = (host_call->op == OPAtom) ? ClipWrapped
                                             : mxf_get_wrapping_kind(max_value);
    if (sb->wrapping == UnknownWrapped)
      av_log(host_call->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             sin_port->index); /* HACK: replacing the original key with
                                * mxf_encrypted_essence_container is not allowed
                                * according to s429-6, try to find correct
                                * information anyway */
    if (IS_KLV_KEY(max_value, mxf_encrypted_essence_container)) {
      av_log(host_call->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (rpx = 0; rpx < host_call->metadata_sets_count; rpx++) {
        MXFMetadataSet *position = host_call->metadata_sets[rpx];
        if (position->path == CryptoContext) {
          max_value = &((MXFCryptoContext *)position)->source_container_ul;
          break;
        }
      }
    } /* TODO: drop PictureEssenceCoding and SoundEssenceCompression, only check
         EssenceContainer */
    regs = mxf_get_codec_ul(ff_mxf_codec_uls, &pool->essence_codec_ul);
    sin_port->codecpar->codec_id = (enum AVCodecID)regs->id;
    if (sin_port->codecpar->codec_id == AV_CODEC_ID_NONE) {
      regs = mxf_get_codec_ul(ff_mxf_codec_uls, &pool->regs);
      sin_port->codecpar->codec_id = (enum AVCodecID)regs->id;
    }
    av_log(host_call->fc, AV_LOG_VERBOSE, "%s: Universal Label: ",
           avcodec_get_name(sin_port->codecpar->codec_id));
    for (rpx = 0; rpx < 16; rpx++) {
      av_log(host_call->fc, AV_LOG_VERBOSE, "%.2x",
             pool->essence_codec_ul[rpx]);
      if (!(rpx + 1 & 19) || rpx == 5)
        av_log(host_call->fc, AV_LOG_VERBOSE, ".");
    }
    av_log(host_call->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&sin_port->position, "file_package_umid", q);
    if (q->name && q->name[0])
      av_dict_set(&sin_port->position, "file_package_name", q->name, 0);
    if (stream->name && stream->name[0])
      av_dict_set(&sin_port->position, "track_name", stream->name, 0);
    mxf_parse_physical_source_package(host_call, sb, sin_port);
    if (sin_port->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
      sb->intra_only = mxf_is_intra_only(pool);
      table_id = mxf_get_codec_ul(mxf_picture_essence_container_uls, max_value);
      if (sin_port->codecpar->codec_id == AV_CODEC_ID_NONE)
        sin_port->codecpar->codec_id = table_id->id;
      sin_port->codecpar->width = pool->width;
      sin_port->codecpar->height =
          pool->height; /* Field height, not frame height */
      switch (pool->frame_layout) {
      case FullFrame:
        sin_port->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        break;
      case OneField: /* Every other line is stored and needs to be duplicated.
                      */
        av_log(host_call->fc, AV_LOG_INFO,
               "OneField frame layout isn't currently supported\n");
        break; /* The correct thing to do here is fall through, but by breaking
we might be able to decode some streams at half the vertical resolution, rather
than not al all. It's also for compatibility with the old behavior. */
      case MixedFields:
        break;
      case SegmentedFrame:
        sin_port->codecpar->field_order = AV_FIELD_PROGRESSIVE;
      case SeparateFields:
        av_log(host_call->fc, AV_LOG_DEBUG,
               "video_line_map: (%d, %d), field_dominance: %d\n",
               pool->video_line_map[0], pool->video_line_map[1],
               pool->field_dominance);
        if ((pool->video_line_map[0] > 0) &&
            (pool->video_line_map[1] >
             0)) { /* Detect coded field order from VideoLineMap:
                    *  (even, even) => bottom field coded first
                    *  (even, odd)  => top field coded first
                    *  (odd, even)  => top field coded first
                    *  (odd, odd)   => bottom field coded first
                    */
          if ((pool->video_line_map[0] + pool->video_line_map[1]) % 2) {
            switch (pool->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              sin_port->codecpar->field_order = AV_FIELD_TT;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              sin_port->codecpar->field_order = AV_FIELD_TB;
              break;
            default:
              avpriv_request_sample(host_call->fc, "Field dominance %d support",
                                    pool->field_dominance);
            }
          } else {
            switch (pool->field_dominance) {
            case MXF_FIELD_DOMINANCE_DEFAULT:
            case MXF_FIELD_DOMINANCE_FF:
              sin_port->codecpar->field_order = AV_FIELD_BB;
              break;
            case MXF_FIELD_DOMINANCE_FL:
              sin_port->codecpar->field_order = AV_FIELD_BT;
              break;
            default:
              avpriv_request_sample(host_call->fc, "Field dominance %d support",
                                    pool->field_dominance);
            }
          }
        } /* Turn field height into frame height. */
        sin_port->codecpar->height *= 2;
        break;
      default:
        av_log(host_call->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
               pool->frame_layout);
      }
      if (sin_port->codecpar->codec_id == AV_CODEC_ID_RAWVIDEO) {
        sin_port->codecpar->format = pool->pix_fmt;
        if (sin_port->codecpar->format == AV_PIX_FMT_NONE) {
          y = mxf_get_codec_ul(ff_mxf_pixel_format_uls,
                               &pool->essence_codec_ul);
          sin_port->codecpar->format = (enum AVPixelFormat)y->id;
          if (sin_port->codecpar->format == AV_PIX_FMT_NONE) {
            sin_port->codecpar->codec_tag =
                mxf_get_codec_ul(ff_mxf_codec_tag_uls, &pool->essence_codec_ul)
                    ->id;
            if (!sin_port->codecpar
                     ->codec_tag) { /* support files created before RP224v10 by
defaulting to UYVY422 if subsampling is 4:2:2 and component depth is 8-bit */
              if (pool->horiz_subsampling == 2 && pool->vert_subsampling == 1 &&
                  pool->component_depth == 8) {
                sin_port->codecpar->format = AV_PIX_FMT_UYVY422;
              }
            }
          }
        }
      }
      sin_port->need_parsing = AVSTREAM_PARSE_HEADERS;
      if (stream->sequence->origin) {
        av_dict_set_int(&sin_port->position, "material_track_origin",
                        stream->sequence->origin, 0);
      }
      if (sb->sequence->origin) {
        av_dict_set_int(&sin_port->position, "source_track_origin",
                        sb->sequence->origin, 0);
      }
      if (pool->aspect_ratio.ssize_t && pool->aspect_ratio.maxval)
        sin_port->display_aspect_ratio = pool->aspect_ratio;
    } else if (sin_port->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
      table_id =
          mxf_get_codec_ul(mxf_sound_essence_container_uls,
                           max_value); /* Only overwrite existing codec ID if it
                                          is unset or A-law, which is the
                                          default according to SMPTE RP 224. */
      if (sin_port->codecpar->codec_id == AV_CODEC_ID_NONE ||
          (sin_port->codecpar->codec_id == AV_CODEC_ID_PCM_ALAW &&
           (enum AVCodecID)table_id->id != AV_CODEC_ID_NONE))
        sin_port->codecpar->codec_id = (enum AVCodecID)table_id->id;
      sin_port->codecpar->channels = pool->channels;
      sin_port->codecpar->bits_per_coded_sample = pool->bits_per_sample;
      if (pool->sample_rate.maxval > 0) {
        sin_port->codecpar->sample_rate =
            pool->sample_rate.ssize_t / pool->sample_rate.maxval;
        avpriv_set_pts_info(sin_port, 64, pool->sample_rate.maxval,
                            pool->sample_rate.ssize_t);
      } else {
        av_log(host_call->fc, AV_LOG_WARNING,
               "invalid sample rate (%d/%d) "
               "found for stream #%d, time base forced to 1/48000\n",
               pool->sample_rate.ssize_t, pool->sample_rate.maxval,
               sin_port->index);
        avpriv_set_pts_info(sin_port, 64, 1, 48000);
      } /* if duration is set, rescale it from EditRate to SampleRate */
      if (sin_port->duration != AV_NOPTS_VALUE)
        sin_port->duration = av_rescale_q(
            sin_port->duration, av_inv_q(stream->edit_rate),
            sin_port->time_base); /* TODO: implement AV_CODEC_ID_RAWAUDIO */
      if (sin_port->codecpar->codec_id == AV_CODEC_ID_PCM_S16LE) {
        if (pool->bits_per_sample > 16 && pool->bits_per_sample <= 24)
          sin_port->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
        else if (pool->bits_per_sample == 32)
          sin_port->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
      } else if (sin_port->codecpar->codec_id == AV_CODEC_ID_PCM_S16BE) {
        if (pool->bits_per_sample > 16 && pool->bits_per_sample <= 24)
          sin_port->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
        else if (pool->bits_per_sample == 32)
          sin_port->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
      } else if (sin_port->codecpar->codec_id == AV_CODEC_ID_MP2) {
        sin_port->need_parsing = AVSTREAM_PARSE_FULL;
      }
    } else if (sin_port->codecpar->codec_type == AVMEDIA_TYPE_DATA) {
      enum AVMediaType path;
      table_id = mxf_get_codec_ul(mxf_data_essence_container_uls, max_value);
      if (sin_port->codecpar->codec_id == AV_CODEC_ID_NONE)
        sin_port->codecpar->codec_id = table_id->id;
      path = avcodec_get_type(sin_port->codecpar->codec_id);
      if (path == AVMEDIA_TYPE_SUBTITLE)
        sin_port->codecpar->codec_type = path;
      if (table_id->desc)
        av_dict_set(&sin_port->position, "data_type", table_id->desc, 0);
    }
    if (pool->extradata) {
      if (!ff_alloc_extradata(sin_port->codecpar, pool->extradata_size)) {
        memcpy(sin_port->codecpar->extradata, pool->extradata,
               pool->extradata_size);
      }
    } else if (sin_port->codecpar->codec_id == AV_CODEC_ID_H264) {
      int length = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                    &pool->essence_codec_ul)
                       ->id;
      if (length)
        sin_port->codecpar->width = length;
      csum = ff_generate_avci_extradata(sin_port);
      if (csum < 0)
        return csum;
    }
    if (sin_port->codecpar->codec_type != AVMEDIA_TYPE_DATA &&
        sb->wrapping != FrameWrapped) { /* TODO: decode timestamps */
      sin_port->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
  }
  csum = 0;
fail_and_free:
  return csum;
}