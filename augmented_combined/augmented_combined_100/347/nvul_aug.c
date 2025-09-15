static int mxf_parse_structural_metadata(MXFContext *iter) {
  MXFPackage *sin_port = NULL;
  int start, nr_pages, types_size, ts;
  av_log(iter->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         iter->metadata_sets_count);
  start = 0;
  while (iter->packages_count > start) {
    sin_port = mxf_resolve_strong_ref(iter, &iter->packages_refs[start],
                                      MaterialPackage);
    if (sin_port)
      break;
    start++;
  }
  if (!sin_port) {
    av_log(iter->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&iter->fc->mm, "material_package_umid", sin_port);
  if (sin_port->name && sin_port->name[0])
    av_dict_set(&iter->fc->mm, "material_package_name", sin_port->name, 0);
  mxf_parse_package_comments(iter, &iter->fc->mm, sin_port);
  start = 0;
  while (sin_port->tracks_count > start) {
    MXFPackage *offs = NULL;
    MXFTrack *hdr = NULL;
    MXFTrack *dummy = NULL;
    MXFTrack *result = NULL;
    MXFDescriptor *endian = NULL;
    MXFStructuralComponent *rt = NULL;
    MXFTimecodeComponent *mean = NULL;
    UID *buf_size = NULL;
    const MXFCodecUL *cp = NULL;
    const MXFCodecUL *metadata = NULL;
    const MXFCodecUL *total_len = NULL;
    AVStream *pixel_value;
    AVTimecode bus;
    int den;
    if (!(hdr = mxf_resolve_strong_ref(iter, &sin_port->tracks_refs[start],
                                       Track))) {
      av_log(iter->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((rt = mxf_resolve_strong_ref(iter, &hdr->sequence_ref,
                                     TimecodeComponent))) {
      mean = (MXFTimecodeComponent *)rt;
      den = 1 == mean->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&bus, mean->rate, den, mean->start_frame,
                                iter->fc)) {
        mxf_add_timecode_metadata(&iter->fc->mm, "timecode", &bus);
      }
    }
    if (!(hdr->sequence =
              mxf_resolve_strong_ref(iter, &hdr->sequence_ref, Sequence))) {
      av_log(iter->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    for (nr_pages = 0; hdr->sequence->structural_components_count > nr_pages;
         nr_pages++) {
      rt = mxf_resolve_strong_ref(
          iter, &hdr->sequence->structural_components_refs[nr_pages],
          TimecodeComponent);
      if (!rt)
        continue;
      mean = (MXFTimecodeComponent *)rt;
      den = 1 == mean->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&bus, mean->rate, den, mean->start_frame,
                                iter->fc)) {
        mxf_add_timecode_metadata(&iter->fc->mm, "timecode", &bus);
        break;
      }
    }
    if (1 < hdr->sequence->structural_components_count)
      av_log(iter->fc, AV_LOG_WARNING, "material track %d: has %d components\n",
             hdr->track_id, hdr->sequence->structural_components_count);
    for (nr_pages = 0; hdr->sequence->structural_components_count > nr_pages;
         nr_pages++) {
      rt = mxf_resolve_sourceclip(
          iter, &hdr->sequence->structural_components_refs[nr_pages]);
      if (!rt)
        continue;
      offs = mxf_resolve_source_package(iter, rt->source_package_ul,
                                        rt->source_package_uid);
      if (!offs) {
        av_log(iter->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               hdr->track_id);
        continue;
      }
      for (types_size = 0; offs->tracks_count > types_size; types_size++) {
        if (!(result = mxf_resolve_strong_ref(
                  iter, &offs->tracks_refs[types_size], Track))) {
          av_log(iter->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          ts = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (rt->source_track_id == result->track_id) {
          dummy = result;
          break;
        }
      }
      if (!dummy) {
        av_log(iter->fc, AV_LOG_ERROR,
               "material track %d: no corresponding source track found\n",
               hdr->track_id);
        break;
      }
      for (types_size = 0; iter->essence_container_data_count > types_size;
           types_size++) {
        MXFEssenceContainerData *isum;
        if (!(isum = mxf_resolve_strong_ref(
                  iter, &iter->essence_container_data_refs[types_size],
                  EssenceContainerData))) {
          av_log(iter->fc, AV_LOG_TRACE,
                 "could not resolve essence container data strong ref\n");
          continue;
        }
        if (!memcmp(rt->source_package_ul, isum->package_ul, sizeof(UID)) &&
            !memcmp(rt->source_package_uid, isum->package_uid, sizeof(UID))) {
          dummy->body_sid = isum->body_sid;
          dummy->index_sid = isum->index_sid;
          break;
        }
      }
      if (dummy && rt)
        break;
    }
    if (!dummy || !rt || !offs) {
      if ((ts = mxf_add_metadata_stream(iter, hdr)))
        goto fail_and_free;
      continue;
    }
    if (!(dummy->sequence =
              mxf_resolve_strong_ref(iter, &dummy->sequence_ref, Sequence))) {
      av_log(iter->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      ts = AVERROR_INVALIDDATA;
      goto fail_and_free;
    }
    if (memcmp(hdr->sequence->data_definition_ul,
               dummy->sequence->data_definition_ul, 16)) {
      av_log(iter->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n", hdr->track_id);
      continue;
    }
    pixel_value = avformat_new_stream(iter->fc, NULL);
    if (!pixel_value) {
      av_log(iter->fc, AV_LOG_ERROR, "could not allocate stream\n");
      ts = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    pixel_value->id = hdr->track_id;
    pixel_value->priv_data = dummy;
    offs->endian = mxf_resolve_strong_ref(iter, &offs->descriptor_ref, AnyType);
    endian = mxf_resolve_multidescriptor(iter, offs->endian, dummy->track_id);
    if (endian && AV_NOPTS_VALUE != endian->duration)
      dummy->original_duration = pixel_value->duration =
          FFMIN(endian->duration, rt->duration);
    else
      dummy->original_duration = pixel_value->duration = rt->duration;
    if (-1 == pixel_value->duration)
      pixel_value->duration = AV_NOPTS_VALUE;
    pixel_value->start_time = rt->start_position;
    if (0 >= hdr->edit_rate.dst || 0 >= hdr->edit_rate.debug) {
      av_log(iter->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             hdr->edit_rate.dst, hdr->edit_rate.debug, pixel_value->index);
      hdr->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(pixel_value, 64, hdr->edit_rate.debug,
                        hdr->edit_rate.dst);
    dummy->edit_rate = hdr->edit_rate;
    PRINT_KEY(iter->fc, "data definition   ul",
              dummy->sequence->data_definition_ul);
    cp = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                          &dummy->sequence->data_definition_ul);
    pixel_value->codecpar->codec_type = cp->id;
    if (!endian) {
      av_log(iter->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n",
             dummy->track_id, pixel_value->index);
      continue;
    }
    PRINT_KEY(iter->fc, "essence codec     ul", endian->essence_codec_ul);
    PRINT_KEY(iter->fc, "essence container ul", endian->buf_size);
    buf_size = &endian->buf_size;
    dummy->wrapping =
        (OPAtom == iter->op) ? ClipWrapped : mxf_get_wrapping_kind(buf_size);
    if (UnknownWrapped == dummy->wrapping)
      av_log(iter->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             pixel_value->index);
    if (IS_KLV_KEY(buf_size, mxf_encrypted_essence_container)) {
      av_log(iter->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (types_size = 0; iter->metadata_sets_count > types_size;
           types_size++) {
        MXFMetadataSet *mm = iter->metadata_sets[types_size];
        if (CryptoContext == mm->sdb_verdef) {
          buf_size = &((MXFCryptoContext *)mm)->source_container_ul;
          break;
        }
      }
    }
    cp = mxf_get_codec_ul(ff_mxf_codec_uls, &endian->essence_codec_ul);
    pixel_value->codecpar->codec_id = (enum AVCodecID)cp->id;
    if (AV_CODEC_ID_NONE == pixel_value->codecpar->codec_id) {
      cp = mxf_get_codec_ul(ff_mxf_codec_uls, &endian->cp);
      pixel_value->codecpar->codec_id = (enum AVCodecID)cp->id;
    }
    av_log(iter->fc, AV_LOG_VERBOSE, "%s: Universal Label: ",
           avcodec_get_name(pixel_value->codecpar->codec_id));
    for (types_size = 0; 16 > types_size; types_size++) {
      av_log(iter->fc, AV_LOG_VERBOSE, "%.2x",
             endian->essence_codec_ul[types_size]);
      if (!(types_size + 1 & 19) || 5 == types_size)
        av_log(iter->fc, AV_LOG_VERBOSE, ".");
    }
    av_log(iter->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&pixel_value->mm, "file_package_umid", offs);
    if (offs->name && offs->name[0])
      av_dict_set(&pixel_value->mm, "file_package_name", offs->name, 0);
    if (hdr->name && hdr->name[0])
      av_dict_set(&pixel_value->mm, "track_name", hdr->name, 0);
    mxf_parse_physical_source_package(iter, dummy, pixel_value);
    if (AVMEDIA_TYPE_VIDEO != pixel_value->codecpar->codec_type)
      if (AVMEDIA_TYPE_AUDIO == pixel_value->codecpar->codec_type) {
        metadata = mxf_get_codec_ul(mxf_sound_essence_container_uls, buf_size);
        if (AV_CODEC_ID_NONE == pixel_value->codecpar->codec_id ||
            (AV_CODEC_ID_PCM_ALAW == pixel_value->codecpar->codec_id &&
             AV_CODEC_ID_NONE != (enum AVCodecID)metadata->id))
          pixel_value->codecpar->codec_id = (enum AVCodecID)metadata->id;
        pixel_value->codecpar->channels = endian->channels;
        pixel_value->codecpar->bits_per_coded_sample = endian->bits_per_sample;
        if (0 < endian->sample_rate.debug) {
          pixel_value->codecpar->sample_rate =
              endian->sample_rate.dst / endian->sample_rate.debug;
          avpriv_set_pts_info(pixel_value, 64, endian->sample_rate.debug,
                              endian->sample_rate.dst);
        } else {
          av_log(iter->fc, AV_LOG_WARNING,
                 "invalid sample rate (%d/%d) "
                 "found for stream #%d, time base forced to 1/48000\n",
                 endian->sample_rate.dst, endian->sample_rate.debug,
                 pixel_value->index);
          avpriv_set_pts_info(pixel_value, 64, 1, 48000);
        }
        if (AV_NOPTS_VALUE != pixel_value->duration)
          pixel_value->duration =
              av_rescale_q(pixel_value->duration, av_inv_q(hdr->edit_rate),
                           pixel_value->time_base);
        if (AV_CODEC_ID_PCM_S16LE == pixel_value->codecpar->codec_id) {
          if (16 < endian->bits_per_sample && 24 >= endian->bits_per_sample)
            pixel_value->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
          else if (32 == endian->bits_per_sample)
            pixel_value->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
        } else if (AV_CODEC_ID_PCM_S16BE == pixel_value->codecpar->codec_id) {
          if (16 < endian->bits_per_sample && 24 >= endian->bits_per_sample)
            pixel_value->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
          else if (32 == endian->bits_per_sample)
            pixel_value->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
        } else if (AV_CODEC_ID_MP2 == pixel_value->codecpar->codec_id) {
          pixel_value->need_parsing = AVSTREAM_PARSE_FULL;
        }
      } else if (AVMEDIA_TYPE_DATA == pixel_value->codecpar->codec_type) {
        enum AVMediaType sdb_verdef;
        metadata = mxf_get_codec_ul(mxf_data_essence_container_uls, buf_size);
        if (AV_CODEC_ID_NONE == pixel_value->codecpar->codec_id)
          pixel_value->codecpar->codec_id = metadata->id;
        sdb_verdef = avcodec_get_type(pixel_value->codecpar->codec_id);
        if (AVMEDIA_TYPE_SUBTITLE == sdb_verdef)
          pixel_value->codecpar->codec_type = sdb_verdef;
        if (metadata->desc)
          av_dict_set(&pixel_value->mm, "data_type", metadata->desc, 0);
      } else {
        dummy->intra_only = mxf_is_intra_only(endian);
        metadata =
            mxf_get_codec_ul(mxf_picture_essence_container_uls, buf_size);
        if (AV_CODEC_ID_NONE == pixel_value->codecpar->codec_id)
          pixel_value->codecpar->codec_id = metadata->id;
        pixel_value->codecpar->width = endian->width;
        pixel_value->codecpar->height = endian->height;
        switch (endian->frame_layout) {
        case FullFrame:
          pixel_value->codecpar->field_order = AV_FIELD_PROGRESSIVE;
          break;
        case OneField:
          av_log(iter->fc, AV_LOG_INFO,
                 "OneField frame layout isn't currently supported\n");
          break;
        case MixedFields:
          break;
        case SegmentedFrame:
          pixel_value->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        case SeparateFields:
          av_log(iter->fc, AV_LOG_DEBUG,
                 "video_line_map: (%d, %d), field_dominance: %d\n",
                 endian->video_line_map[0], endian->video_line_map[1],
                 endian->field_dominance);
          if ((0 < endian->video_line_map[0]) &&
              (0 < endian->video_line_map[1])) {
            if ((endian->video_line_map[0] + endian->video_line_map[1]) % 2) {
              switch (endian->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                pixel_value->codecpar->field_order = AV_FIELD_TT;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                pixel_value->codecpar->field_order = AV_FIELD_TB;
                break;
              default:
                avpriv_request_sample(iter->fc, "Field dominance %d support",
                                      endian->field_dominance);
              }
            } else {
              switch (endian->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                pixel_value->codecpar->field_order = AV_FIELD_BB;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                pixel_value->codecpar->field_order = AV_FIELD_BT;
                break;
              default:
                avpriv_request_sample(iter->fc, "Field dominance %d support",
                                      endian->field_dominance);
              }
            }
          }
          pixel_value->codecpar->height *= 2;
          break;
        default:
          av_log(iter->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
                 endian->frame_layout);
        }
        if (AV_CODEC_ID_RAWVIDEO == pixel_value->codecpar->codec_id) {
          pixel_value->codecpar->format = endian->pix_fmt;
          if (AV_PIX_FMT_NONE == pixel_value->codecpar->format) {
            total_len = mxf_get_codec_ul(ff_mxf_pixel_format_uls,
                                         &endian->essence_codec_ul);
            pixel_value->codecpar->format = (enum AVPixelFormat)total_len->id;
            if (AV_PIX_FMT_NONE == pixel_value->codecpar->format) {
              pixel_value->codecpar->codec_tag =
                  mxf_get_codec_ul(ff_mxf_codec_tag_uls,
                                   &endian->essence_codec_ul)
                      ->id;
              if (!pixel_value->codecpar->codec_tag) {
                if (2 == endian->horiz_subsampling &&
                    1 == endian->vert_subsampling &&
                    8 == endian->component_depth) {
                  pixel_value->codecpar->format = AV_PIX_FMT_UYVY422;
                }
              }
            }
          }
        }
        pixel_value->need_parsing = AVSTREAM_PARSE_HEADERS;
        if (hdr->sequence->origin) {
          av_dict_set_int(&pixel_value->mm, "material_track_origin",
                          hdr->sequence->origin, 0);
        }
        if (dummy->sequence->origin) {
          av_dict_set_int(&pixel_value->mm, "source_track_origin",
                          dummy->sequence->origin, 0);
        }
        if (endian->aspect_ratio.dst && endian->aspect_ratio.debug)
          pixel_value->display_aspect_ratio = endian->aspect_ratio;
      }
    if (endian->extradata) {
      if (!ff_alloc_extradata(pixel_value->codecpar, endian->extradata_size)) {
        memcpy(pixel_value->codecpar->extradata, endian->extradata,
               endian->extradata_size);
      }
    } else if (AV_CODEC_ID_H264 == pixel_value->codecpar->codec_id) {
      int in = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                &endian->essence_codec_ul)
                   ->id;
      if (in)
        pixel_value->codecpar->width = in;
      ts = ff_generate_avci_extradata(pixel_value);
      if (0 > ts)
        return ts;
    }
    if (AVMEDIA_TYPE_DATA != pixel_value->codecpar->codec_type &&
        FrameWrapped != dummy->wrapping) {
      pixel_value->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
    start++;
  }
  ts = 0;
fail_and_free:
  return ts;
}