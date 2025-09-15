static void gf_m2ts_process_pmt(GF_M2TS_Demuxer *ts, GF_M2TS_SECTION_ES *pmt,
                                GF_List *input, u8 table_id, u16 obj,
                                u8 packets, u8 last_section_number, u32 ldblk) {
  u32 output_len, next, desc_len, oldval, nb_es, i;
  u32 success;
  u32 tile;
  u32 cnt, bits, nb_shvc, nb_shvc_temp, nb_mhvc, nb_mhvc_temp;
  unsigned char *data;
  GF_M2TS_Section *uid;
  GF_Err e = GF_OK;
  if (!(ldblk & GF_M2TS_TABLE_END))
    return;
  nb_es = 0;
  if ((ldblk & GF_M2TS_TABLE_REPEAT) && !(ldblk & GF_M2TS_TABLE_UPDATE)) {
    if (ts->on_event)
      ts->on_event(ts, GF_M2TS_EVT_PMT_REPEAT, pmt->program);
    return;
  }
  if (pmt->sec->demux_restarted) {
    pmt->sec->demux_restarted = 0;
    return;
  }
  GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
         ("[MPEG-2 TS] PMT Found or updated\n"));
  success = gf_list_count(input);
  if (1 < success) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PMT on multiple sections not supported\n"));
  }
  uid = (GF_M2TS_Section *)gf_list_get(input, 0);
  data = uid->data;
  tile = uid->tile;
  pmt->program->pcr_pid = ((data[0] & 0x1f) << 8) | data[1];
  output_len = ((data[2] & 0xf) << 8) | data[3];
  if (0 != output_len) {
    u8 tag, len;
    u32 first_loop_len = 0;
    tag = data[4];
    len = data[5];
    for (; first_loop_len < output_len;) {
      if (GF_M2TS_MPEG4_IOD_DESCRIPTOR != tag)
        if (GF_M2TS_METADATA_POINTER_DESCRIPTOR == tag) {
          GF_BitStream *data;
          GF_M2TS_MetadataPointerDescriptor *src;
          data = gf_bs_new((char *)data + 6, len, GF_BITSTREAM_READ);
          src = gf_m2ts_read_metadata_pointer_descriptor(data, len);
          gf_bs_del(data);
          if (src->application_format_identifier == GF_M2TS_META_ID3 &&
              src->format_identifier == GF_M2TS_META_ID3 &&
              src->carriage_flag == METADATA_CARRIAGE_SAME_TS) {
            pmt->program->metadata_pointer_descriptor = src;
          } else {
            gf_m2ts_metadata_pointer_descriptor_del(src);
          }
        } else {
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("[MPEG-2 TS] Skipping descriptor (0x%x) and others not "
                  "supported\n",
                  tag));
        }
      else {
        u32 size;
        GF_BitStream *sign;
        sign = gf_bs_new((char *)data + 8, len - 2, GF_BITSTREAM_READ);
        if (pmt->program->pmt_iod)
          gf_odf_desc_del((GF_Descriptor *)pmt->program->pmt_iod);
        e = gf_odf_parse_descriptor(
            sign, (GF_Descriptor **)&pmt->program->pmt_iod, &size);
        gf_bs_del(sign);
        if (GF_OK == e) {
          if (pmt->program->pmt_iod)
            pmt->program->pmt_iod->ServiceID = pmt->program->number;
          if (!gf_list_count(pmt->program->pmt_iod->ESDescriptors)) {
            gf_odf_desc_del((GF_Descriptor *)pmt->program->pmt_iod);
            pmt->program->pmt_iod = NULL;
          }
        }
      }
      first_loop_len += 2 + len;
    }
  }
  if (4 + output_len >= tile)
    return;
  data += 4 + output_len;
  tile -= 4 + output_len;
  next = 0;
  i = 0;
  while (gf_list_count(ts->programs) > i) {
    GF_M2TS_Program *prog = (GF_M2TS_Program *)gf_list_get(ts->programs, i);
    if (pmt->exception == prog->pmt_pid) {
      break;
    }
    i++;
  }
  cnt = bits = nb_shvc = nb_shvc_temp = nb_mhvc = nb_mhvc_temp = 0;
  while (tile > next) {
    GF_M2TS_PES *pes = NULL;
    GF_M2TS_SECTION_ES *start = NULL;
    GF_M2TS_ES *stream = NULL;
    Bool block = 0;
    u32 exception, p_cp, magick_restrict;
    p_cp = data[0];
    exception = ((data[1] & 0x1f) << 8) | data[2];
    desc_len = ((data[3] & 0xf) << 8) | data[4];
    GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("stream_type :%d \n", p_cp));
    switch (p_cp) {
    case GF_M2TS_VIDEO_MPEG1:
    case GF_M2TS_VIDEO_MPEG2:
    case GF_M2TS_VIDEO_DCII:
    case GF_M2TS_VIDEO_MPEG4:
    case GF_M2TS_SYSTEMS_MPEG4_PES:
    case GF_M2TS_VIDEO_H264:
    case GF_M2TS_VIDEO_SVC:
    case GF_M2TS_VIDEO_MVCD:
    case GF_M2TS_VIDEO_HEVC:
    case GF_M2TS_VIDEO_HEVC_MCTS:
    case GF_M2TS_VIDEO_HEVC_TEMPORAL:
    case GF_M2TS_VIDEO_SHVC:
    case GF_M2TS_VIDEO_SHVC_TEMPORAL:
    case GF_M2TS_VIDEO_MHVC:
    case GF_M2TS_VIDEO_MHVC_TEMPORAL:
      block = 1;
    case GF_M2TS_AUDIO_MPEG1:
    case GF_M2TS_AUDIO_MPEG2:
    case GF_M2TS_AUDIO_AAC:
    case GF_M2TS_AUDIO_LATM_AAC:
    case GF_M2TS_AUDIO_AC3:
    case GF_M2TS_AUDIO_DTS:
    case GF_M2TS_MHAS_MAIN:
    case GF_M2TS_MHAS_AUX:
    case GF_M2TS_SUBTITLE_DVB:
    case GF_M2TS_METADATA_PES:
      GF_SAFEALLOC(pes, GF_M2TS_PES);
      if (!pes) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", exception));
        return;
      }
      pes->cc = -1;
      pes->flags = GF_M2TS_ES_IS_PES;
      if (block)
        pes->flags |= GF_M2TS_INHERIT_PCR;
      stream = (GF_M2TS_ES *)pes;
      break;
    case GF_M2TS_PRIVATE_DATA:
      GF_SAFEALLOC(pes, GF_M2TS_PES);
      if (!pes) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", exception));
        return;
      }
      pes->cc = -1;
      pes->flags = GF_M2TS_ES_IS_PES;
      stream = (GF_M2TS_ES *)pes;
      break;
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
      GF_SAFEALLOC(start, GF_M2TS_SECTION_ES);
      if (!start) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", exception));
        return;
      }
      stream = (GF_M2TS_ES *)start;
      stream->flags |= GF_M2TS_ES_IS_SECTION;
      if (GF_M2TS_SYSTEMS_MPEG4_SECTIONS == p_cp) {
        start->sec =
            gf_m2ts_section_filter_new(gf_m2ts_process_mpeg4section, 0);
        if (!pmt->program->additional_ods) {
          pmt->program->additional_ods = gf_list_new();
          ts->has_4on2 = 1;
        }
      }
      break;
    case GF_M2TS_13818_6_ANNEX_A:
    case GF_M2TS_13818_6_ANNEX_B:
    case GF_M2TS_13818_6_ANNEX_C:
    case GF_M2TS_13818_6_ANNEX_D:
    case GF_M2TS_PRIVATE_SECTION:
    case GF_M2TS_QUALITY_SEC:
    case GF_M2TS_MORE_SEC:
      GF_SAFEALLOC(start, GF_M2TS_SECTION_ES);
      if (!start) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", exception));
        return;
      }
      stream = (GF_M2TS_ES *)start;
      stream->flags |= GF_M2TS_ES_IS_SECTION;
      stream->exception = exception;
      stream->service_id = pmt->program->number;
      if (GF_M2TS_PRIVATE_SECTION == p_cp) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("AIT sections on pid %d\n", exception));
      } else if (p_cp != GF_M2TS_QUALITY_SEC)
        if (p_cp == GF_M2TS_MORE_SEC) {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("MORE sections on pid %d\n", exception));
        } else {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("stream type DSM CC user private sections on pid %d \n",
                  exception));
        }
      else {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("Quality metadata sections on pid %d\n", exception));
      }
      start->sec = gf_m2ts_section_filter_new(NULL, 1);
      break;
    case GF_M2TS_MPE_SECTIONS:
      if (!ts->prefix_present) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("stream type MPE found : pid = %d \n", exception));
#ifdef GPAC_ENABLE_MPE stream = gf_dvb_mpe_section_new();
        if (stream->flags & GF_M2TS_ES_IS_SECTION) {
          ((GF_M2TS_SECTION_ES *)stream)->sec =
              gf_m2ts_section_filter_new(NULL, 1);
        }
#endif break;
      }
    default:
      GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
             ("[MPEG-2 TS] Stream type (0x%x) for PID %d not supported\n", p_cp,
              exception));
      break;
    }
    if (stream) {
      stream->p_cp = (GF_M2TS_PRIVATE_DATA == p_cp) ? 0 : p_cp;
      stream->program = pmt->program;
      stream->exception = exception;
      stream->component_tag = -1;
    }
    next += 5;
    data += 5;
    while (desc_len) {
      u8 tag = data[0];
      u32 len = data[1];
      if (stream) {
        switch (tag) {
        case GF_M2TS_ISO_639_LANGUAGE_DESCRIPTOR:
          if (pes)
            pes->lang = GF_4CC('   ', data[2], data[3], data[4]);
          break;
        case GF_M2TS_MPEG4_SL_DESCRIPTOR:
          stream->mpeg4_es_id = ((u32)data[2] & 0x1f) << 8 | data[3];
          stream->flags |= GF_M2TS_ES_IS_SL;
          break;
        case GF_M2TS_REGISTRATION_DESCRIPTOR:
          magick_restrict = GF_4CC(data[2], data[3], data[4], data[5]);
          switch (magick_restrict) {
          case GF_M2TS_RA_STREAM_AC3:
            stream->p_cp = GF_M2TS_AUDIO_AC3;
            break;
          case GF_M2TS_RA_STREAM_VC1:
            stream->p_cp = GF_M2TS_VIDEO_VC1;
            break;
          case GF_M2TS_RA_STREAM_GPAC:
            if (len == 8) {
              stream->p_cp = GF_4CC(data[6], data[7], data[8], data[9]);
              stream->flags |= GF_M2TS_GPAC_CODEC_ID;
              break;
            }
          default:
            GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                   ("Unknown registration descriptor %s\n",
                    gf_4cc_to_str(magick_restrict)));
            break;
          }
          break;
        case GF_M2TS_DVB_EAC3_DESCRIPTOR:
          stream->p_cp = GF_M2TS_AUDIO_EC3;
          break;
        case GF_M2TS_DVB_DATA_BROADCAST_ID_DESCRIPTOR: {
          u32 position = data[2] << 8 | data[3];
          if ((position == 0xB) && start && !start->sec) {
            start->sec = gf_m2ts_section_filter_new(NULL, 1);
          }
        } break;
        case GF_M2TS_DVB_SUBTITLING_DESCRIPTOR:
          if (pes) {
            pes->sub.language[0] = data[2];
            pes->sub.language[1] = data[3];
            pes->sub.language[2] = data[4];
            pes->sub.type = data[5];
            pes->sub.composition_page_id = (data[6] << 8) | data[7];
            pes->sub.sdb = (data[8] << 8) | data[9];
          }
          stream->p_cp = GF_M2TS_DVB_SUBTITLE;
          break;
        case GF_M2TS_DVB_STREAM_IDENTIFIER_DESCRIPTOR: {
          stream->component_tag = data[2];
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("Component Tag: %d on Program %d\n", stream->component_tag,
                  stream->program->number));
        } break;
        case GF_M2TS_DVB_TELETEXT_DESCRIPTOR:
          stream->p_cp = GF_M2TS_DVB_TELETEXT;
          break;
        case GF_M2TS_DVB_VBI_DATA_DESCRIPTOR:
          stream->p_cp = GF_M2TS_DVB_VBI;
          break;
        case GF_M2TS_HIERARCHY_DESCRIPTOR:
          if (pes) {
            u8 hierarchy_embedded_layer_index;
            GF_BitStream *hbs =
                gf_bs_new((const char *)data, tile, GF_BITSTREAM_READ);
            gf_bs_read_int(hbs, 16);
            gf_bs_read_int(hbs, 1);
            gf_bs_read_int(hbs, 1);
            gf_bs_read_int(hbs, 1);
            gf_bs_read_int(hbs, 1);
            gf_bs_read_int(hbs, 4);
            gf_bs_read_int(hbs, 2);
            gf_bs_read_int(hbs, 6);
            gf_bs_read_int(hbs, 1);
            gf_bs_read_int(hbs, 1);
            hierarchy_embedded_layer_index = gf_bs_read_int(hbs, 6);
            gf_bs_read_int(hbs, 2);
            gf_bs_read_int(hbs, 6);
            gf_bs_del(hbs);
            pes->depends_on_pid = 1 + hierarchy_embedded_layer_index;
          }
          break;
        case GF_M2TS_METADATA_DESCRIPTOR: {
          GF_BitStream *metadatad_bs;
          GF_M2TS_MetadataDescriptor *protocol;
          metadatad_bs = gf_bs_new((char *)data + 2, len, GF_BITSTREAM_READ);
          protocol = gf_m2ts_read_metadata_descriptor(metadatad_bs, len);
          gf_bs_del(metadatad_bs);
          if (protocol->application_format_identifier == GF_M2TS_META_ID3 &&
              protocol->format_identifier == GF_M2TS_META_ID3) {
            if (pes) {
              pes->metadata_descriptor = protocol;
              pes->p_cp = GF_M2TS_METADATA_ID3_HLS;
            }
          } else {
            gf_m2ts_metadata_descriptor_del(protocol);
          }
        } break;
        default:
          GF_LOG(
              GF_LOG_DEBUG, GF_LOG_CONTAINER,
              ("[MPEG-2 TS] skipping descriptor (0x%x) not supported\n", tag));
          break;
        }
      }
      data += len + 2;
      next += len + 2;
      if (len + 2 > desc_len) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Invalid PMT es descriptor size for PID %d\n",
                exception));
        break;
      }
      desc_len -= len + 2;
    }
    if (stream && !stream->p_cp) {
      gf_free(stream);
      stream = NULL;
      GF_LOG(
          GF_LOG_ERROR, GF_LOG_CONTAINER,
          ("[MPEG-2 TS] Private Stream type (0x%x) for PID %d not supported\n",
           p_cp, exception));
    }
    if (!stream)
      continue;
    if (ts->ess[exception]) {
      if (ldblk & GF_M2TS_TABLE_FOUND) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] PID %d reused across programs %d and %d, not "
                "completely supported\n",
                exception, ts->ess[exception]->program->number,
                stream->program->number));
        gf_list_add(pmt->program->streams, stream);
        if (!(stream->flags & GF_M2TS_ES_IS_SECTION))
          gf_m2ts_set_pes_framing(pes, GF_M2TS_PES_FRAMING_SKIP);
        nb_es++;
        stream = NULL;
      } else {
        GF_M2TS_ES *magick = ts->ess[stream->exception];
        if ((magick->p_cp == stream->p_cp) &&
            ((magick->flags & GF_M2TS_ES_STATIC_FLAGS_MASK) ==
             (stream->flags & GF_M2TS_ES_STATIC_FLAGS_MASK)) &&
            (magick->mpeg4_es_id == stream->mpeg4_es_id) &&
            ((magick->flags & GF_M2TS_ES_IS_SECTION) ||
             ((GF_M2TS_PES *)magick)->lang == ((GF_M2TS_PES *)stream)->lang)) {
          gf_free(stream);
          stream = NULL;
        } else {
          gf_m2ts_es_del(magick, ts);
          ts->ess[stream->exception] = NULL;
        }
      }
    }
    if (stream) {
      ts->ess[stream->exception] = stream;
      gf_list_add(pmt->program->streams, stream);
      if (!(stream->flags & GF_M2TS_ES_IS_SECTION))
        gf_m2ts_set_pes_framing(pes, GF_M2TS_PES_FRAMING_SKIP);
      nb_es++;
      if (GF_M2TS_VIDEO_HEVC == stream->p_cp)
        cnt++;
      else if (GF_M2TS_VIDEO_HEVC_TEMPORAL == stream->p_cp)
        bits++;
      else if (stream->p_cp == GF_M2TS_VIDEO_SHVC)
        nb_shvc++;
      else if (stream->p_cp == GF_M2TS_VIDEO_SHVC_TEMPORAL)
        nb_shvc_temp++;
      else if (stream->p_cp == GF_M2TS_VIDEO_MHVC)
        nb_mhvc++;
      else if (stream->p_cp == GF_M2TS_VIDEO_MHVC_TEMPORAL)
        nb_mhvc_temp++;
    }
  }
  if (bits + nb_shvc + nb_shvc_temp + nb_mhvc + nb_mhvc_temp) {
    for (i = 0; gf_list_count(pmt->program->streams) > i; i++) {
      GF_M2TS_PES *stream =
          (GF_M2TS_PES *)gf_list_get(pmt->program->streams, i);
      if (!(stream->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (stream->depends_on_pid)
        continue;
      switch (stream->p_cp) {
      case GF_M2TS_VIDEO_HEVC_TEMPORAL:
        stream->depends_on_pid = 1;
        break;
      case GF_M2TS_VIDEO_SHVC:
        if (!bits)
          stream->depends_on_pid = 1;
        else
          stream->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_SHVC_TEMPORAL:
        stream->depends_on_pid = 3;
        break;
      case GF_M2TS_VIDEO_MHVC:
        if (!bits)
          stream->depends_on_pid = 1;
        else
          stream->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_MHVC_TEMPORAL:
        if (!bits)
          stream->depends_on_pid = 2;
        else
          stream->depends_on_pid = 3;
        break;
      }
    }
  }
  if (nb_es) {
    u32 i;
    i = 0;
    while (gf_list_count(pmt->program->streams) > i) {
      GF_M2TS_PES *request = NULL;
      GF_M2TS_PES *stream =
          (GF_M2TS_PES *)gf_list_get(pmt->program->streams, i);
      if (!(stream->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (!stream->depends_on_pid)
        continue;
      request = (GF_M2TS_PES *)gf_list_get(pmt->program->streams,
                                           stream->depends_on_pid);
      if (request) {
        stream->depends_on_pid = request->exception;
      } else {
        GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
               ("[M2TS] Wrong dependency index in hierarchy descriptor, "
                "assuming non-scalable stream\n"));
        stream->depends_on_pid = 0;
      }
      i++;
    }
    oldval = (ldblk & GF_M2TS_TABLE_FOUND) ? GF_M2TS_EVT_PMT_FOUND
                                           : GF_M2TS_EVT_PMT_UPDATE;
    if (ts->on_event)
      ts->on_event(ts, oldval, pmt->program);
  } else {
    if (ts->on_event)
      ts->on_event(ts, GF_M2TS_EVT_PMT_REPEAT, pmt->program);
  }
}