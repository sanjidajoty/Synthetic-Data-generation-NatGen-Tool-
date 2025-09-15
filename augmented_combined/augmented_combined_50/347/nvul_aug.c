static int mxf_parse_structural_metadata(MXFContext *mxf) {
  MXFPackage *line = NULL;
  int offs, j, k, class_name;
  av_log(mxf->fc, AV_LOG_TRACE, "metadata sets count %d\n",
         mxf->metadata_sets_count);
  offs = 0;
  while (mxf->packages_count > offs) {
    line =
        mxf_resolve_strong_ref(mxf, &mxf->packages_refs[offs], MaterialPackage);
    if (line)
      break;
    offs++;
  }
  if (!line) {
    av_log(mxf->fc, AV_LOG_ERROR, "no material package found\n");
    return AVERROR_INVALIDDATA;
  }
  mxf_add_umid_metadata(&mxf->fc->pmt, "material_package_umid", line);
  if (line->name && line->name[0])
    av_dict_set(&mxf->fc->pmt, "material_package_name", line->name, 0);
  mxf_parse_package_comments(mxf, &mxf->fc->pmt, line);
  offs = 0;
  while (line->tracks_count > offs) {
    MXFPackage *output_len = NULL;
    MXFTrack *material_track = NULL;
    MXFTrack *source_track = NULL;
    MXFTrack *temp_track = NULL;
    MXFDescriptor *ic = NULL;
    MXFStructuralComponent *component = NULL;
    MXFTimecodeComponent *mxf_tc = NULL;
    UID *essence_container_ul = NULL;
    const MXFCodecUL *codec_ul = NULL;
    const MXFCodecUL *container_ul = NULL;
    const MXFCodecUL *pix_fmt_ul = NULL;
    AVStream *end;
    AVTimecode cur;
    int override;
    if (!(material_track =
              mxf_resolve_strong_ref(mxf, &line->tracks_refs[offs], Track))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve material track strong ref\n");
      continue;
    }
    if ((component = mxf_resolve_strong_ref(mxf, &material_track->sequence_ref,
                                            TimecodeComponent))) {
      mxf_tc = (MXFTimecodeComponent *)component;
      override = 1 == mxf_tc->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&cur, mxf_tc->rate, override,
                                mxf_tc->start_frame, mxf->fc)) {
        mxf_add_timecode_metadata(&mxf->fc->pmt, "timecode", &cur);
      }
    }
    if (!(material_track->sequence = mxf_resolve_strong_ref(
              mxf, &material_track->sequence_ref, Sequence))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve material track sequence strong ref\n");
      continue;
    }
    for (j = 0; material_track->sequence->structural_components_count > j;
         j++) {
      component = mxf_resolve_strong_ref(
          mxf, &material_track->sequence->structural_components_refs[j],
          TimecodeComponent);
      if (!component)
        continue;
      mxf_tc = (MXFTimecodeComponent *)component;
      override = 1 == mxf_tc->drop_frame ? AV_TIMECODE_FLAG_DROPFRAME : 0;
      if (0 == av_timecode_init(&cur, mxf_tc->rate, override,
                                mxf_tc->start_frame, mxf->fc)) {
        mxf_add_timecode_metadata(&mxf->fc->pmt, "timecode", &cur);
        break;
      }
    }
    if (1 < material_track->sequence->structural_components_count)
      av_log(mxf->fc, AV_LOG_WARNING, "material track %d: has %d components\n",
             material_track->track_id,
             material_track->sequence->structural_components_count);
    for (j = 0; material_track->sequence->structural_components_count > j;
         j++) {
      component = mxf_resolve_sourceclip(
          mxf, &material_track->sequence->structural_components_refs[j]);
      if (!component)
        continue;
      output_len = mxf_resolve_source_package(mxf, component->source_package_ul,
                                              component->source_package_uid);
      if (!output_len) {
        av_log(mxf->fc, AV_LOG_TRACE,
               "material track %d: no corresponding source package found\n",
               material_track->track_id);
        continue;
      }
      for (k = 0; output_len->tracks_count > k; k++) {
        if (!(temp_track = mxf_resolve_strong_ref(
                  mxf, &output_len->tracks_refs[k], Track))) {
          av_log(mxf->fc, AV_LOG_ERROR,
                 "could not resolve source track strong ref\n");
          class_name = AVERROR_INVALIDDATA;
          goto fail_and_free;
        }
        if (temp_track->track_id == component->source_track_id) {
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
      for (k = 0; mxf->essence_container_data_count > k; k++) {
        MXFEssenceContainerData *essence_data;
        if (!(essence_data = mxf_resolve_strong_ref(
                  mxf, &mxf->essence_container_data_refs[k],
                  EssenceContainerData))) {
          av_log(mxf->fc, AV_LOG_TRACE,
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
    if (!source_track || !component || !output_len) {
      if ((class_name = mxf_add_metadata_stream(mxf, material_track)))
        goto fail_and_free;
      continue;
    }
    if (!(source_track->sequence = mxf_resolve_strong_ref(
              mxf, &source_track->sequence_ref, Sequence))) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "could not resolve source track sequence strong ref\n");
      class_name = AVERROR_INVALIDDATA;
      goto fail_and_free;
    }
    if (memcmp(material_track->sequence->data_definition_ul,
               source_track->sequence->data_definition_ul, 16)) {
      av_log(mxf->fc, AV_LOG_ERROR,
             "material track %d: DataDefinition mismatch\n",
             material_track->track_id);
      continue;
    }
    end = avformat_new_stream(mxf->fc, NULL);
    if (!end) {
      av_log(mxf->fc, AV_LOG_ERROR, "could not allocate stream\n");
      class_name = AVERROR(ENOMEM);
      goto fail_and_free;
    }
    end->id = material_track->track_id;
    end->priv_data = source_track;
    output_len->ic =
        mxf_resolve_strong_ref(mxf, &output_len->descriptor_ref, AnyType);
    ic = mxf_resolve_multidescriptor(mxf, output_len->ic,
                                     source_track->track_id);
    if (ic && AV_NOPTS_VALUE != ic->duration)
      source_track->original_duration = end->duration =
          FFMIN(ic->duration, component->duration);
    else
      source_track->original_duration = end->duration = component->duration;
    if (-1 == end->duration)
      end->duration = AV_NOPTS_VALUE;
    end->start_time = component->start_position;
    if (0 >= material_track->edit_rate.text ||
        0 >= material_track->edit_rate.module) {
      av_log(mxf->fc, AV_LOG_WARNING,
             "Invalid edit rate (%d/%d) found on stream #%d, "
             "defaulting to 25/1\n",
             material_track->edit_rate.text, material_track->edit_rate.module,
             end->index);
      material_track->edit_rate = (AVRational){25, 1};
    }
    avpriv_set_pts_info(end, 64, material_track->edit_rate.module,
                        material_track->edit_rate.text);
    source_track->edit_rate = material_track->edit_rate;
    PRINT_KEY(mxf->fc, "data definition   ul",
              source_track->sequence->data_definition_ul);
    codec_ul = mxf_get_codec_ul(ff_mxf_data_definition_uls,
                                &source_track->sequence->data_definition_ul);
    end->codecpar->codec_type = codec_ul->id;
    if (!ic) {
      av_log(mxf->fc, AV_LOG_INFO,
             "source track %d: stream %d, no descriptor found\n",
             source_track->track_id, end->index);
      continue;
    }
    PRINT_KEY(mxf->fc, "essence codec     ul", ic->essence_codec_ul);
    PRINT_KEY(mxf->fc, "essence container ul", ic->essence_container_ul);
    essence_container_ul = &ic->essence_container_ul;
    source_track->wrapping = (OPAtom == mxf->op)
                                 ? ClipWrapped
                                 : mxf_get_wrapping_kind(essence_container_ul);
    if (UnknownWrapped == source_track->wrapping)
      av_log(mxf->fc, AV_LOG_INFO, "wrapping of stream %d is unknown\n",
             end->index);
    if (IS_KLV_KEY(essence_container_ul, mxf_encrypted_essence_container)) {
      av_log(mxf->fc, AV_LOG_INFO, "broken encrypted mxf file\n");
      for (k = 0; mxf->metadata_sets_count > k; k++) {
        MXFMetadataSet *pmt = mxf->metadata_sets[k];
        if (pmt->argv == CryptoContext) {
          essence_container_ul =
              &((MXFCryptoContext *)pmt)->source_container_ul;
          break;
        }
      }
    }
    codec_ul = mxf_get_codec_ul(ff_mxf_codec_uls, &ic->essence_codec_ul);
    end->codecpar->codec_id = (enum AVCodecID)codec_ul->id;
    if (AV_CODEC_ID_NONE == end->codecpar->codec_id) {
      codec_ul = mxf_get_codec_ul(ff_mxf_codec_uls, &ic->codec_ul);
      end->codecpar->codec_id = (enum AVCodecID)codec_ul->id;
    }
    av_log(mxf->fc, AV_LOG_VERBOSE,
           "%s: Universal Label: ", avcodec_get_name(end->codecpar->codec_id));
    for (k = 0; 16 > k; k++) {
      av_log(mxf->fc, AV_LOG_VERBOSE, "%.2x", ic->essence_codec_ul[k]);
      if (!(k + 1 & 19) || 5 == k)
        av_log(mxf->fc, AV_LOG_VERBOSE, ".");
    }
    av_log(mxf->fc, AV_LOG_VERBOSE, "\n");
    mxf_add_umid_metadata(&end->pmt, "file_package_umid", output_len);
    if (output_len->name && output_len->name[0])
      av_dict_set(&end->pmt, "file_package_name", output_len->name, 0);
    if (material_track->name && material_track->name[0])
      av_dict_set(&end->pmt, "track_name", material_track->name, 0);
    mxf_parse_physical_source_package(mxf, source_track, end);
    if (AVMEDIA_TYPE_VIDEO != end->codecpar->codec_type)
      if (AVMEDIA_TYPE_AUDIO == end->codecpar->codec_type) {
        container_ul = mxf_get_codec_ul(mxf_sound_essence_container_uls,
                                        essence_container_ul);
        if (end->codecpar->codec_id == AV_CODEC_ID_NONE ||
            (end->codecpar->codec_id == AV_CODEC_ID_PCM_ALAW &&
             (enum AVCodecID)container_ul->id != AV_CODEC_ID_NONE))
          end->codecpar->codec_id = (enum AVCodecID)container_ul->id;
        end->codecpar->channels = ic->channels;
        end->codecpar->bits_per_coded_sample = ic->bits_per_sample;
        if (ic->sample_rate.module > 0) {
          end->codecpar->sample_rate =
              ic->sample_rate.text / ic->sample_rate.module;
          avpriv_set_pts_info(end, 64, ic->sample_rate.module,
                              ic->sample_rate.text);
        } else {
          av_log(mxf->fc, AV_LOG_WARNING,
                 "invalid sample rate (%d/%d) "
                 "found for stream #%d, time base forced to 1/48000\n",
                 ic->sample_rate.text, ic->sample_rate.module, end->index);
          avpriv_set_pts_info(end, 64, 1, 48000);
        }
        if (end->duration != AV_NOPTS_VALUE)
          end->duration =
              av_rescale_q(end->duration, av_inv_q(material_track->edit_rate),
                           end->time_base);
        if (end->codecpar->codec_id == AV_CODEC_ID_PCM_S16LE) {
          if (ic->bits_per_sample > 16 && ic->bits_per_sample <= 24)
            end->codecpar->codec_id = AV_CODEC_ID_PCM_S24LE;
          else if (ic->bits_per_sample == 32)
            end->codecpar->codec_id = AV_CODEC_ID_PCM_S32LE;
        } else if (end->codecpar->codec_id == AV_CODEC_ID_PCM_S16BE) {
          if (ic->bits_per_sample > 16 && ic->bits_per_sample <= 24)
            end->codecpar->codec_id = AV_CODEC_ID_PCM_S24BE;
          else if (ic->bits_per_sample == 32)
            end->codecpar->codec_id = AV_CODEC_ID_PCM_S32BE;
        } else if (end->codecpar->codec_id == AV_CODEC_ID_MP2) {
          end->need_parsing = AVSTREAM_PARSE_FULL;
        }
      } else if (end->codecpar->codec_type == AVMEDIA_TYPE_DATA) {
        enum AVMediaType argv;
        container_ul = mxf_get_codec_ul(mxf_data_essence_container_uls,
                                        essence_container_ul);
        if (end->codecpar->codec_id == AV_CODEC_ID_NONE)
          end->codecpar->codec_id = container_ul->id;
        argv = avcodec_get_type(end->codecpar->codec_id);
        if (argv == AVMEDIA_TYPE_SUBTITLE)
          end->codecpar->codec_type = argv;
        if (container_ul->desc)
          av_dict_set(&end->pmt, "data_type", container_ul->desc, 0);
      } else {
        source_track->intra_only = mxf_is_intra_only(ic);
        container_ul = mxf_get_codec_ul(mxf_picture_essence_container_uls,
                                        essence_container_ul);
        if (AV_CODEC_ID_NONE == end->codecpar->codec_id)
          end->codecpar->codec_id = container_ul->id;
        end->codecpar->width = ic->width;
        end->codecpar->height = ic->height;
        switch (ic->frame_layout) {
        case FullFrame:
          end->codecpar->field_order = AV_FIELD_PROGRESSIVE;
          break;
        case OneField:
          av_log(mxf->fc, AV_LOG_INFO,
                 "OneField frame layout isn't currently supported\n");
          break;
        case MixedFields:
          break;
        case SegmentedFrame:
          end->codecpar->field_order = AV_FIELD_PROGRESSIVE;
        case SeparateFields:
          av_log(mxf->fc, AV_LOG_DEBUG,
                 "video_line_map: (%d, %d), field_dominance: %d\n",
                 ic->video_line_map[0], ic->video_line_map[1],
                 ic->field_dominance);
          if ((ic->video_line_map[0] > 0) && (ic->video_line_map[1] > 0)) {
            if ((ic->video_line_map[0] + ic->video_line_map[1]) % 2) {
              switch (ic->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                end->codecpar->field_order = AV_FIELD_TT;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                end->codecpar->field_order = AV_FIELD_TB;
                break;
              default:
                avpriv_request_sample(mxf->fc, "Field dominance %d support",
                                      ic->field_dominance);
              }
            } else {
              switch (ic->field_dominance) {
              case MXF_FIELD_DOMINANCE_DEFAULT:
              case MXF_FIELD_DOMINANCE_FF:
                end->codecpar->field_order = AV_FIELD_BB;
                break;
              case MXF_FIELD_DOMINANCE_FL:
                end->codecpar->field_order = AV_FIELD_BT;
                break;
              default:
                avpriv_request_sample(mxf->fc, "Field dominance %d support",
                                      ic->field_dominance);
              }
            }
          }
          end->codecpar->height *= 2;
          break;
        default:
          av_log(mxf->fc, AV_LOG_INFO, "Unknown frame layout type: %d\n",
                 ic->frame_layout);
        }
        if (AV_CODEC_ID_RAWVIDEO == end->codecpar->codec_id) {
          end->codecpar->format = ic->pix_fmt;
          if (end->codecpar->format == AV_PIX_FMT_NONE) {
            pix_fmt_ul = mxf_get_codec_ul(ff_mxf_pixel_format_uls,
                                          &ic->essence_codec_ul);
            end->codecpar->format = (enum AVPixelFormat)pix_fmt_ul->id;
            if (end->codecpar->format == AV_PIX_FMT_NONE) {
              end->codecpar->codec_tag =
                  mxf_get_codec_ul(ff_mxf_codec_tag_uls, &ic->essence_codec_ul)
                      ->id;
              if (!end->codecpar->codec_tag) {
                if (ic->horiz_subsampling == 2 && ic->vert_subsampling == 1 &&
                    ic->component_depth == 8) {
                  end->codecpar->format = AV_PIX_FMT_UYVY422;
                }
              }
            }
          }
        }
        end->need_parsing = AVSTREAM_PARSE_HEADERS;
        if (material_track->sequence->origin) {
          av_dict_set_int(&end->pmt, "material_track_origin",
                          material_track->sequence->origin, 0);
        }
        if (source_track->sequence->origin) {
          av_dict_set_int(&end->pmt, "source_track_origin",
                          source_track->sequence->origin, 0);
        }
        if (ic->aspect_ratio.text && ic->aspect_ratio.module)
          end->display_aspect_ratio = ic->aspect_ratio;
      }
    if (ic->extradata) {
      if (!ff_alloc_extradata(end->codecpar, ic->extradata_size)) {
        memcpy(end->codecpar->extradata, ic->extradata, ic->extradata_size);
      }
    } else if (AV_CODEC_ID_H264 == end->codecpar->codec_id) {
      int stream = mxf_get_codec_ul(mxf_intra_only_picture_coded_width,
                                    &ic->essence_codec_ul)
                       ->id;
      if (stream)
        end->codecpar->width = stream;
      class_name = ff_generate_avci_extradata(end);
      if (class_name < 0)
        return class_name;
    }
    if (AVMEDIA_TYPE_DATA != end->codecpar->codec_type &&
        FrameWrapped != source_track->wrapping) {
      end->need_parsing = AVSTREAM_PARSE_TIMESTAMPS;
    }
    offs++;
  }
  class_name = 0;
fail_and_free:
  return class_name;
}