static void gf_m2ts_process_pmt(GF_M2TS_Demuxer *ts,
                                GF_M2TS_SECTION_ES *methods, GF_List *rq_iov,
                                u8 table_id, u16 ex_table_id, u8 version_number,
                                u8 prcvind, u32 str_type) {
  u32 sdb_parent, pos, xid, nibble, unknown3, mm;
  u32 nb_sections;
  u32 ts;
  u32 infile, nb_hevc_temp, nb_shvc, nb_shvc_temp, mask, sockfd;
  unsigned char *data;
  GF_M2TS_Section *section;
  GF_Err dev = GF_OK;
  if (!(str_type & GF_M2TS_TABLE_END))
    return;
  unknown3 = 0;
  if ((str_type & GF_M2TS_TABLE_REPEAT) && !(str_type & GF_M2TS_TABLE_UPDATE)) {
    if (ts->on_event)
      ts->on_event(ts, GF_M2TS_EVT_PMT_REPEAT, methods->program);
    return;
  }
  if (methods->sec->demux_restarted) {
    methods->sec->demux_restarted = 0;
    return;
  }
  GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
         ("[MPEG-2 TS] PMT Found or updated\n"));
  nb_sections = gf_list_count(rq_iov);
  if (1 < nb_sections) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PMT on multiple sections not supported\n"));
  }
  section = (GF_M2TS_Section *)gf_list_get(rq_iov, 0);
  data = section->data;
  ts = section->ts;
  methods->program->pcr_pid = ((data[0] & 0x1f) << 8) | data[1];
  sdb_parent = ((data[2] & 0xf) << 8) | data[3];
  if (0 != sdb_parent) {
    u8 block, vda_name;
    u32 settings = 0;
    block = data[4];
    vda_name = data[5];
    for (; settings < sdb_parent;) {
      if (GF_M2TS_MPEG4_IOD_DESCRIPTOR == block) {
        u32 maxval;
        GF_BitStream *iod_bs;
        iod_bs = gf_bs_new((char *)data + 8, vda_name - 2, GF_BITSTREAM_READ);
        if (methods->program->pmt_iod)
          gf_odf_desc_del((GF_Descriptor *)methods->program->pmt_iod);
        dev = gf_odf_parse_descriptor(
            iod_bs, (GF_Descriptor **)&methods->program->pmt_iod, &maxval);
        gf_bs_del(iod_bs);
        if (GF_OK == dev) {
          if (methods->program->pmt_iod)
            methods->program->pmt_iod->ServiceID = methods->program->number;
          if (!gf_list_count(methods->program->pmt_iod->ESDescriptors)) {
            gf_odf_desc_del((GF_Descriptor *)methods->program->pmt_iod);
            methods->program->pmt_iod = NULL;
          }
        }
      } else if (GF_M2TS_METADATA_POINTER_DESCRIPTOR == block) {
        GF_BitStream *metadatapd_bs;
        GF_M2TS_MetadataPointerDescriptor *metapd;
        metadatapd_bs =
            gf_bs_new((char *)data + 6, vda_name, GF_BITSTREAM_READ);
        metapd =
            gf_m2ts_read_metadata_pointer_descriptor(metadatapd_bs, vda_name);
        gf_bs_del(metadatapd_bs);
        if (metapd->application_format_identifier == GF_M2TS_META_ID3 &&
            metapd->format_identifier == GF_M2TS_META_ID3 &&
            metapd->carriage_flag == METADATA_CARRIAGE_SAME_TS) {
          methods->program->metadata_pointer_descriptor = metapd;
        } else {
          gf_m2ts_metadata_pointer_descriptor_del(metapd);
        }
      } else {
        GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Skipping descriptor (0x%x) and others not "
                "supported\n",
                block));
      }
      settings += 2 + vda_name;
    }
  }
  if (4 + sdb_parent >= ts)
    return;
  data += 4 + sdb_parent;
  ts -= 4 + sdb_parent;
  pos = 0;
  mm = 0;
  while (gf_list_count(ts->programs) > mm) {
    GF_M2TS_Program *proto = (GF_M2TS_Program *)gf_list_get(ts->programs, mm);
    if (methods->s == proto->pmt_pid) {
      break;
    }
    mm++;
  }
  infile = nb_hevc_temp = nb_shvc = nb_shvc_temp = mask = sockfd = 0;
  while (ts > pos) {
    GF_M2TS_PES *src_size = NULL;
    GF_M2TS_SECTION_ES *ses = NULL;
    GF_M2TS_ES *es = NULL;
    Bool inherit_pcr = 0;
    u32 s, stream_type, compact_pixels;
    stream_type = data[0];
    s = ((data[1] & 0x1f) << 8) | data[2];
    xid = ((data[3] & 0xf) << 8) | data[4];
    GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("stream_type :%d \n", stream_type));
    switch (stream_type) {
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
      inherit_pcr = 1;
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
      GF_SAFEALLOC(src_size, GF_M2TS_PES);
      if (!src_size) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", s));
        return;
      }
      src_size->cc = -1;
      src_size->flags = GF_M2TS_ES_IS_PES;
      if (inherit_pcr)
        src_size->flags |= GF_M2TS_INHERIT_PCR;
      es = (GF_M2TS_ES *)src_size;
      break;
    case GF_M2TS_PRIVATE_DATA:
      GF_SAFEALLOC(src_size, GF_M2TS_PES);
      if (!src_size) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", s));
        return;
      }
      src_size->cc = -1;
      src_size->flags = GF_M2TS_ES_IS_PES;
      es = (GF_M2TS_ES *)src_size;
      break;
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
      GF_SAFEALLOC(ses, GF_M2TS_SECTION_ES);
      if (!ses) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", s));
        return;
      }
      es = (GF_M2TS_ES *)ses;
      es->flags |= GF_M2TS_ES_IS_SECTION;
      if (GF_M2TS_SYSTEMS_MPEG4_SECTIONS == stream_type) {
        ses->sec = gf_m2ts_section_filter_new(gf_m2ts_process_mpeg4section, 0);
        if (!methods->program->additional_ods) {
          methods->program->additional_ods = gf_list_new();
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
      GF_SAFEALLOC(ses, GF_M2TS_SECTION_ES);
      if (!ses) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", s));
        return;
      }
      es = (GF_M2TS_ES *)ses;
      es->flags |= GF_M2TS_ES_IS_SECTION;
      es->s = s;
      es->service_id = methods->program->number;
      if (GF_M2TS_PRIVATE_SECTION != stream_type)
        if (stream_type == GF_M2TS_QUALITY_SEC) {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("Quality metadata sections on pid %d\n", s));
        } else if (stream_type == GF_M2TS_MORE_SEC) {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("MORE sections on pid %d\n", s));
        } else {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("stream type DSM CC user private sections on pid %d \n", s));
        }
      else {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER, ("AIT sections on pid %d\n", s));
      }
      ses->sec = gf_m2ts_section_filter_new(NULL, 1);
      break;
    case GF_M2TS_MPE_SECTIONS:
      if (!ts->prefix_present) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("stream type MPE found : pid = %d \n", s));
#ifdef GPAC_ENABLE_MPE es = gf_dvb_mpe_section_new();
        if (es->flags & GF_M2TS_ES_IS_SECTION) {
          ((GF_M2TS_SECTION_ES *)es)->sec = gf_m2ts_section_filter_new(NULL, 1);
        }
#endif break;
      }
    default:
      GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
             ("[MPEG-2 TS] Stream type (0x%x) for PID %d not supported\n",
              stream_type, s));
      break;
    }
    if (es) {
      es->stream_type = (GF_M2TS_PRIVATE_DATA == stream_type) ? 0 : stream_type;
      es->program = methods->program;
      es->s = s;
      es->component_tag = -1;
    }
    pos += 5;
    data += 5;
    for (; xid;) {
      u8 block = data[0];
      u32 vda_name = data[1];
      if (es) {
        switch (block) {
        case GF_M2TS_ISO_639_LANGUAGE_DESCRIPTOR:
          if (src_size)
            src_size->lang = GF_4CC('   ', data[2], data[3], data[4]);
          break;
        case GF_M2TS_MPEG4_SL_DESCRIPTOR:
          es->mpeg4_es_id = ((u32)data[2] & 0x1f) << 8 | data[3];
          es->flags |= GF_M2TS_ES_IS_SL;
          break;
        case GF_M2TS_REGISTRATION_DESCRIPTOR:
          compact_pixels = GF_4CC(data[2], data[3], data[4], data[5]);
          switch (compact_pixels) {
          case GF_M2TS_RA_STREAM_AC3:
            es->stream_type = GF_M2TS_AUDIO_AC3;
            break;
          case GF_M2TS_RA_STREAM_VC1:
            es->stream_type = GF_M2TS_VIDEO_VC1;
            break;
          case GF_M2TS_RA_STREAM_GPAC:
            if (vda_name == 8) {
              es->stream_type = GF_4CC(data[6], data[7], data[8], data[9]);
              es->flags |= GF_M2TS_GPAC_CODEC_ID;
              break;
            }
          default:
            GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                   ("Unknown registration descriptor %s\n",
                    gf_4cc_to_str(compact_pixels)));
            break;
          }
          break;
        case GF_M2TS_DVB_EAC3_DESCRIPTOR:
          es->stream_type = GF_M2TS_AUDIO_EC3;
          break;
        case GF_M2TS_DVB_DATA_BROADCAST_ID_DESCRIPTOR: {
          u32 id = data[2] << 8 | data[3];
          if ((id == 0xB) && ses && !ses->sec) {
            ses->sec = gf_m2ts_section_filter_new(NULL, 1);
          }
        } break;
        case GF_M2TS_DVB_SUBTITLING_DESCRIPTOR:
          if (src_size) {
            src_size->sub.dst[0] = data[2];
            src_size->sub.dst[1] = data[3];
            src_size->sub.dst[2] = data[4];
            src_size->sub.type = data[5];
            src_size->sub.composition_page_id = (data[6] << 8) | data[7];
            src_size->sub.ancillary_page_id = (data[8] << 8) | data[9];
          }
          es->stream_type = GF_M2TS_DVB_SUBTITLE;
          break;
        case GF_M2TS_DVB_STREAM_IDENTIFIER_DESCRIPTOR: {
          es->component_tag = data[2];
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("Component Tag: %d on Program %d\n", es->component_tag,
                  es->program->number));
        } break;
        case GF_M2TS_DVB_TELETEXT_DESCRIPTOR:
          es->stream_type = GF_M2TS_DVB_TELETEXT;
          break;
        case GF_M2TS_DVB_VBI_DATA_DESCRIPTOR:
          es->stream_type = GF_M2TS_DVB_VBI;
          break;
        case GF_M2TS_HIERARCHY_DESCRIPTOR:
          if (src_size) {
            u8 hierarchy_embedded_layer_index;
            GF_BitStream *position =
                gf_bs_new((const char *)data, ts, GF_BITSTREAM_READ);
            gf_bs_read_int(position, 16);
            gf_bs_read_int(position, 1);
            gf_bs_read_int(position, 1);
            gf_bs_read_int(position, 1);
            gf_bs_read_int(position, 1);
            gf_bs_read_int(position, 4);
            gf_bs_read_int(position, 2);
            gf_bs_read_int(position, 6);
            gf_bs_read_int(position, 1);
            gf_bs_read_int(position, 1);
            hierarchy_embedded_layer_index = gf_bs_read_int(position, 6);
            gf_bs_read_int(position, 2);
            gf_bs_read_int(position, 6);
            gf_bs_del(position);
            src_size->depends_on_pid = 1 + hierarchy_embedded_layer_index;
          }
          break;
        case GF_M2TS_METADATA_DESCRIPTOR: {
          GF_BitStream *buf;
          GF_M2TS_MetadataDescriptor *next_out;
          buf = gf_bs_new((char *)data + 2, vda_name, GF_BITSTREAM_READ);
          next_out = gf_m2ts_read_metadata_descriptor(buf, vda_name);
          gf_bs_del(buf);
          if (next_out->application_format_identifier == GF_M2TS_META_ID3 &&
              next_out->format_identifier == GF_M2TS_META_ID3) {
            if (src_size) {
              src_size->metadata_descriptor = next_out;
              src_size->stream_type = GF_M2TS_METADATA_ID3_HLS;
            }
          } else {
            gf_m2ts_metadata_descriptor_del(next_out);
          }
        } break;
        default:
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("[MPEG-2 TS] skipping descriptor (0x%x) not supported\n",
                  block));
          break;
        }
      }
      data += vda_name + 2;
      pos += vda_name + 2;
      if (vda_name + 2 > xid) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Invalid PMT es descriptor size for PID %d\n", s));
        break;
      }
      xid -= vda_name + 2;
    }
    if (es && !es->stream_type) {
      gf_free(es);
      es = NULL;
      GF_LOG(
          GF_LOG_ERROR, GF_LOG_CONTAINER,
          ("[MPEG-2 TS] Private Stream type (0x%x) for PID %d not supported\n",
           stream_type, s));
    }
    if (!es)
      continue;
    if (ts->ess[s]) {
      if (str_type & GF_M2TS_TABLE_FOUND) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] PID %d reused across programs %d and %d, not "
                "completely supported\n",
                s, ts->ess[s]->program->number, es->program->number));
        gf_list_add(methods->program->streams, es);
        if (!(es->flags & GF_M2TS_ES_IS_SECTION))
          gf_m2ts_set_pes_framing(src_size, GF_M2TS_PES_FRAMING_SKIP);
        unknown3++;
        es = NULL;
      } else {
        GF_M2TS_ES *o_es = ts->ess[es->s];
        if ((o_es->stream_type == es->stream_type) &&
            ((o_es->flags & GF_M2TS_ES_STATIC_FLAGS_MASK) ==
             (es->flags & GF_M2TS_ES_STATIC_FLAGS_MASK)) &&
            (o_es->mpeg4_es_id == es->mpeg4_es_id) &&
            ((o_es->flags & GF_M2TS_ES_IS_SECTION) ||
             ((GF_M2TS_PES *)o_es)->lang == ((GF_M2TS_PES *)es)->lang)) {
          gf_free(es);
          es = NULL;
        } else {
          gf_m2ts_es_del(o_es, ts);
          ts->ess[es->s] = NULL;
        }
      }
    }
    if (es) {
      ts->ess[es->s] = es;
      gf_list_add(methods->program->streams, es);
      if (!(es->flags & GF_M2TS_ES_IS_SECTION))
        gf_m2ts_set_pes_framing(src_size, GF_M2TS_PES_FRAMING_SKIP);
      unknown3++;
    }
    if (GF_M2TS_VIDEO_HEVC != es->stream_type)
      if (GF_M2TS_VIDEO_HEVC_TEMPORAL == es->stream_type)
        nb_hevc_temp++;
      else if (es->stream_type == GF_M2TS_VIDEO_SHVC)
        nb_shvc++;
      else if (es->stream_type == GF_M2TS_VIDEO_SHVC_TEMPORAL)
        nb_shvc_temp++;
      else if (es->stream_type == GF_M2TS_VIDEO_MHVC)
        mask++;
      else if (es->stream_type == GF_M2TS_VIDEO_MHVC_TEMPORAL)
        sockfd++;
      else
        infile++;
  }
  if (nb_hevc_temp + nb_shvc + nb_shvc_temp + mask + sockfd) {
    for (mm = 0; gf_list_count(methods->program->streams) > mm; mm++) {
      GF_M2TS_PES *es =
          (GF_M2TS_PES *)gf_list_get(methods->program->streams, mm);
      if (!(es->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (es->depends_on_pid)
        continue;
      switch (es->stream_type) {
      case GF_M2TS_VIDEO_HEVC_TEMPORAL:
        es->depends_on_pid = 1;
        break;
      case GF_M2TS_VIDEO_SHVC:
        if (!nb_hevc_temp)
          es->depends_on_pid = 1;
        else
          es->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_SHVC_TEMPORAL:
        es->depends_on_pid = 3;
        break;
      case GF_M2TS_VIDEO_MHVC:
        if (!nb_hevc_temp)
          es->depends_on_pid = 1;
        else
          es->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_MHVC_TEMPORAL:
        if (!nb_hevc_temp)
          es->depends_on_pid = 2;
        else
          es->depends_on_pid = 3;
        break;
      }
    }
  }
  if (unknown3) {
    u32 mm;
    for (mm = 0; gf_list_count(methods->program->streams) > mm; mm++) {
      GF_M2TS_PES *an_es = NULL;
      GF_M2TS_PES *es =
          (GF_M2TS_PES *)gf_list_get(methods->program->streams, mm);
      if (!(es->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (!es->depends_on_pid)
        continue;
      an_es = (GF_M2TS_PES *)gf_list_get(methods->program->streams,
                                         es->depends_on_pid);
      if (an_es) {
        es->depends_on_pid = an_es->s;
      } else {
        GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
               ("[M2TS] Wrong dependency index in hierarchy descriptor, "
                "assuming non-scalable stream\n"));
        es->depends_on_pid = 0;
      }
    }
    nibble = (str_type & GF_M2TS_TABLE_FOUND) ? GF_M2TS_EVT_PMT_FOUND
                                              : GF_M2TS_EVT_PMT_UPDATE;
    if (ts->on_event)
      ts->on_event(ts, nibble, methods->program);
  } else {
    if (ts->on_event)
      ts->on_event(ts, GF_M2TS_EVT_PMT_REPEAT, methods->program);
  }
}