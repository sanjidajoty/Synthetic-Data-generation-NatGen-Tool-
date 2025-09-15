static void gf_m2ts_process_pmt(GF_M2TS_Demuxer *ref, GF_M2TS_SECTION_ES *priv,
                                GF_List *sgnd, u8 tmp2, u16 quantum_type,
                                u8 self, u8 cp, u32 nl) {
  u32 seg, sin_port, old, flags, start_class, list;
  u32 size_offset;
  u32 unpack_streams;
  u32 magic, k, text, ok, val, desc;
  unsigned char *expr;
  GF_M2TS_Section *rbin;
  GF_Err rqst = GF_OK;
  if (!(nl & GF_M2TS_TABLE_END))
    return;
  start_class = 0;
  if ((nl & GF_M2TS_TABLE_REPEAT) && !(nl & GF_M2TS_TABLE_UPDATE)) {
    if (ref->on_event)
      ref->on_event(ref, GF_M2TS_EVT_PMT_REPEAT, priv->program);
    return;
  }
  if (priv->sec->demux_restarted) {
    priv->sec->demux_restarted = 0;
    return;
  }
  GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
         ("[MPEG-2 TS] PMT Found or updated\n"));
  size_offset = gf_list_count(sgnd);
  if (1 < size_offset) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PMT on multiple sections not supported\n"));
  }
  rbin = (GF_M2TS_Section *)gf_list_get(sgnd, 0);
  expr = rbin->expr;
  unpack_streams = rbin->unpack_streams;
  priv->program->pcr_pid = ((expr[0] & 0x1f) << 8) | expr[1];
  seg = ((expr[2] & 0xf) << 8) | expr[3];
  if (0 != seg) {
    u8 vma, to;
    u32 tag_value = 0;
    vma = expr[4];
    to = expr[5];
    for (; tag_value < seg;) {
      if (GF_M2TS_MPEG4_IOD_DESCRIPTOR == vma) {
        u32 fmt;
        GF_BitStream *rs;
        rs = gf_bs_new((char *)expr + 8, to - 2, GF_BITSTREAM_READ);
        if (priv->program->pmt_iod)
          gf_odf_desc_del((GF_Descriptor *)priv->program->pmt_iod);
        rqst = gf_odf_parse_descriptor(
            rs, (GF_Descriptor **)&priv->program->pmt_iod, &fmt);
        gf_bs_del(rs);
        if (GF_OK == rqst) {
          if (priv->program->pmt_iod)
            priv->program->pmt_iod->ServiceID = priv->program->number;
          if (!gf_list_count(priv->program->pmt_iod->ESDescriptors)) {
            gf_odf_desc_del((GF_Descriptor *)priv->program->pmt_iod);
            priv->program->pmt_iod = NULL;
          }
        }
      } else if (GF_M2TS_METADATA_POINTER_DESCRIPTOR == vma) {
        GF_BitStream *tid;
        GF_M2TS_MetadataPointerDescriptor *section_name;
        tid = gf_bs_new((char *)expr + 6, to, GF_BITSTREAM_READ);
        section_name = gf_m2ts_read_metadata_pointer_descriptor(tid, to);
        gf_bs_del(tid);
        if (GF_M2TS_META_ID3 == section_name->application_format_identifier &&
            GF_M2TS_META_ID3 == section_name->format_identifier &&
            METADATA_CARRIAGE_SAME_TS == section_name->carriage_flag) {
          priv->program->metadata_pointer_descriptor = section_name;
        } else {
          gf_m2ts_metadata_pointer_descriptor_del(section_name);
        }
      } else {
        GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Skipping descriptor (0x%x) and others not "
                "supported\n",
                vma));
      }
      tag_value += 2 + to;
    }
  }
  if (4 + seg >= unpack_streams)
    return;
  expr += 4 + seg;
  unpack_streams -= 4 + seg;
  sin_port = 0;
  list = 0;
  while (gf_list_count(ref->programs) > list) {
    GF_M2TS_Program *debug =
        (GF_M2TS_Program *)gf_list_get(ref->programs, list);
    if (priv->range == debug->pmt_pid) {
      break;
    }
    list++;
  }
  magic = k = text = ok = val = desc = 0;
  while (unpack_streams > sin_port) {
    GF_M2TS_PES *in = NULL;
    GF_M2TS_SECTION_ES *rowbytes = NULL;
    GF_M2TS_ES *t2 = NULL;
    Bool line = 0;
    u32 range, e_shnum, skb;
    e_shnum = expr[0];
    range = ((expr[1] & 0x1f) << 8) | expr[2];
    old = ((expr[3] & 0xf) << 8) | expr[4];
    GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("stream_type :%d \n", e_shnum));
    switch (e_shnum) {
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
      line = 1;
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
      GF_SAFEALLOC(in, GF_M2TS_PES);
      if (!in) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", range));
        return;
      }
      in->cc = -1;
      in->flags = GF_M2TS_ES_IS_PES;
      if (line)
        in->flags |= GF_M2TS_INHERIT_PCR;
      t2 = (GF_M2TS_ES *)in;
      break;
    case GF_M2TS_PRIVATE_DATA:
      GF_SAFEALLOC(in, GF_M2TS_PES);
      if (!in) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", range));
        return;
      }
      in->cc = -1;
      in->flags = GF_M2TS_ES_IS_PES;
      t2 = (GF_M2TS_ES *)in;
      break;
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
      GF_SAFEALLOC(rowbytes, GF_M2TS_SECTION_ES);
      if (!rowbytes) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", range));
        return;
      }
      t2 = (GF_M2TS_ES *)rowbytes;
      t2->flags |= GF_M2TS_ES_IS_SECTION;
      if (GF_M2TS_SYSTEMS_MPEG4_SECTIONS == e_shnum) {
        rowbytes->sec =
            gf_m2ts_section_filter_new(gf_m2ts_process_mpeg4section, 0);
        if (!priv->program->additional_ods) {
          priv->program->additional_ods = gf_list_new();
          ref->has_4on2 = 1;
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
      GF_SAFEALLOC(rowbytes, GF_M2TS_SECTION_ES);
      if (!rowbytes) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", range));
        return;
      }
      t2 = (GF_M2TS_ES *)rowbytes;
      t2->flags |= GF_M2TS_ES_IS_SECTION;
      t2->range = range;
      t2->service_id = priv->program->number;
      if (GF_M2TS_PRIVATE_SECTION != e_shnum)
        if (GF_M2TS_QUALITY_SEC == e_shnum) {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("Quality metadata sections on pid %d\n", range));
        } else if (GF_M2TS_MORE_SEC == e_shnum) {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("MORE sections on pid %d\n", range));
        } else {
          GF_LOG(
              GF_LOG_INFO, GF_LOG_CONTAINER,
              ("stream type DSM CC user private sections on pid %d \n", range));
        }
      else {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("AIT sections on pid %d\n", range));
      }
      rowbytes->sec = gf_m2ts_section_filter_new(NULL, 1);
      break;
    case GF_M2TS_MPE_SECTIONS:
      if (!ref->prefix_present) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("stream type MPE found : pid = %d \n", range));
#ifdef GPAC_ENABLE_MPE t2 = gf_dvb_mpe_section_new();
        if (t2->flags & GF_M2TS_ES_IS_SECTION) {
          ((GF_M2TS_SECTION_ES *)t2)->sec = gf_m2ts_section_filter_new(NULL, 1);
        }
#endif break;
      }
    default:
      GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
             ("[MPEG-2 TS] Stream type (0x%x) for PID %d not supported\n",
              e_shnum, range));
      break;
    }
    if (t2) {
      t2->e_shnum = (GF_M2TS_PRIVATE_DATA == e_shnum) ? 0 : e_shnum;
      t2->program = priv->program;
      t2->range = range;
      t2->component_tag = -1;
    }
    sin_port += 5;
    expr += 5;
    for (; old;) {
      u8 vma = expr[0];
      u32 to = expr[1];
      if (t2) {
        switch (vma) {
        case GF_M2TS_ISO_639_LANGUAGE_DESCRIPTOR:
          if (in)
            in->lang = GF_4CC('   ', expr[2], expr[3], expr[4]);
          break;
        case GF_M2TS_MPEG4_SL_DESCRIPTOR:
          t2->mpeg4_es_id = ((u32)expr[2] & 0x1f) << 8 | expr[3];
          t2->flags |= GF_M2TS_ES_IS_SL;
          break;
        case GF_M2TS_REGISTRATION_DESCRIPTOR:
          skb = GF_4CC(expr[2], expr[3], expr[4], expr[5]);
          switch (skb) {
          case GF_M2TS_RA_STREAM_AC3:
            t2->e_shnum = GF_M2TS_AUDIO_AC3;
            break;
          case GF_M2TS_RA_STREAM_VC1:
            t2->e_shnum = GF_M2TS_VIDEO_VC1;
            break;
          case GF_M2TS_RA_STREAM_GPAC:
            if (8 == to) {
              t2->e_shnum = GF_4CC(expr[6], expr[7], expr[8], expr[9]);
              t2->flags |= GF_M2TS_GPAC_CODEC_ID;
              break;
            }
          default:
            GF_LOG(
                GF_LOG_INFO, GF_LOG_CONTAINER,
                ("Unknown registration descriptor %s\n", gf_4cc_to_str(skb)));
            break;
          }
          break;
        case GF_M2TS_DVB_EAC3_DESCRIPTOR:
          t2->e_shnum = GF_M2TS_AUDIO_EC3;
          break;
        case GF_M2TS_DVB_DATA_BROADCAST_ID_DESCRIPTOR: {
          u32 attr = expr[2] << 8 | expr[3];
          if ((0xB == attr) && rowbytes && !rowbytes->sec) {
            rowbytes->sec = gf_m2ts_section_filter_new(NULL, 1);
          }
        } break;
        case GF_M2TS_DVB_SUBTITLING_DESCRIPTOR:
          if (in) {
            in->sub.compact_pixels[0] = expr[2];
            in->sub.compact_pixels[1] = expr[3];
            in->sub.compact_pixels[2] = expr[4];
            in->sub.traits = expr[5];
            in->sub.repeat = (expr[6] << 8) | expr[7];
            in->sub.g = (expr[8] << 8) | expr[9];
          }
          t2->e_shnum = GF_M2TS_DVB_SUBTITLE;
          break;
        case GF_M2TS_DVB_STREAM_IDENTIFIER_DESCRIPTOR: {
          t2->component_tag = expr[2];
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("Component Tag: %d on Program %d\n", t2->component_tag,
                  t2->program->number));
        } break;
        case GF_M2TS_DVB_TELETEXT_DESCRIPTOR:
          t2->e_shnum = GF_M2TS_DVB_TELETEXT;
          break;
        case GF_M2TS_DVB_VBI_DATA_DESCRIPTOR:
          t2->e_shnum = GF_M2TS_DVB_VBI;
          break;
        case GF_M2TS_HIERARCHY_DESCRIPTOR:
          if (in) {
            u8 prog;
            GF_BitStream *link_shdr = gf_bs_new(
                (const char *)expr, unpack_streams, GF_BITSTREAM_READ);
            gf_bs_read_int(link_shdr, 16);
            gf_bs_read_int(link_shdr, 1);
            gf_bs_read_int(link_shdr, 1);
            gf_bs_read_int(link_shdr, 1);
            gf_bs_read_int(link_shdr, 1);
            gf_bs_read_int(link_shdr, 4);
            gf_bs_read_int(link_shdr, 2);
            gf_bs_read_int(link_shdr, 6);
            gf_bs_read_int(link_shdr, 1);
            gf_bs_read_int(link_shdr, 1);
            prog = gf_bs_read_int(link_shdr, 6);
            gf_bs_read_int(link_shdr, 2);
            gf_bs_read_int(link_shdr, 6);
            gf_bs_del(link_shdr);
            in->depends_on_pid = 1 + prog;
          }
          break;
        case GF_M2TS_METADATA_DESCRIPTOR: {
          GF_BitStream *minlen;
          GF_M2TS_MetadataDescriptor *w;
          minlen = gf_bs_new((char *)expr + 2, to, GF_BITSTREAM_READ);
          w = gf_m2ts_read_metadata_descriptor(minlen, to);
          gf_bs_del(minlen);
          if (GF_M2TS_META_ID3 == w->application_format_identifier &&
              GF_M2TS_META_ID3 == w->format_identifier) {
            if (in) {
              in->metadata_descriptor = w;
              in->e_shnum = GF_M2TS_METADATA_ID3_HLS;
            }
          } else {
            gf_m2ts_metadata_descriptor_del(w);
          }
        } break;
        default:
          GF_LOG(
              GF_LOG_DEBUG, GF_LOG_CONTAINER,
              ("[MPEG-2 TS] skipping descriptor (0x%x) not supported\n", vma));
          break;
        }
      }
      expr += to + 2;
      sin_port += to + 2;
      if (to + 2 > old) {
        GF_LOG(
            GF_LOG_ERROR, GF_LOG_CONTAINER,
            ("[MPEG-2 TS] Invalid PMT es descriptor size for PID %d\n", range));
        break;
      }
      old -= to + 2;
    }
    if (t2 && !t2->e_shnum) {
      gf_free(t2);
      t2 = NULL;
      GF_LOG(
          GF_LOG_ERROR, GF_LOG_CONTAINER,
          ("[MPEG-2 TS] Private Stream type (0x%x) for PID %d not supported\n",
           e_shnum, range));
    }
    if (!t2)
      continue;
    if (ref->ess[range]) {
      if (nl & GF_M2TS_TABLE_FOUND) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] PID %d reused across programs %d and %d, not "
                "completely supported\n",
                range, ref->ess[range]->program->number, t2->program->number));
        gf_list_add(priv->program->streams, t2);
        if (!(t2->flags & GF_M2TS_ES_IS_SECTION))
          gf_m2ts_set_pes_framing(in, GF_M2TS_PES_FRAMING_SKIP);
        start_class++;
        t2 = NULL;
      } else {
        GF_M2TS_ES *start = ref->ess[t2->range];
        if ((t2->e_shnum == start->e_shnum) &&
            ((t2->flags & GF_M2TS_ES_STATIC_FLAGS_MASK) ==
             (start->flags & GF_M2TS_ES_STATIC_FLAGS_MASK)) &&
            (t2->mpeg4_es_id == start->mpeg4_es_id) &&
            ((start->flags & GF_M2TS_ES_IS_SECTION) ||
             ((GF_M2TS_PES *)t2)->lang == ((GF_M2TS_PES *)start)->lang)) {
          gf_free(t2);
          t2 = NULL;
        } else {
          gf_m2ts_es_del(start, ref);
          ref->ess[t2->range] = NULL;
        }
      }
    }
    if (t2) {
      ref->ess[t2->range] = t2;
      gf_list_add(priv->program->streams, t2);
      if (!(t2->flags & GF_M2TS_ES_IS_SECTION))
        gf_m2ts_set_pes_framing(in, GF_M2TS_PES_FRAMING_SKIP);
      start_class++;
    }
    if (GF_M2TS_VIDEO_HEVC != t2->e_shnum)
      if (GF_M2TS_VIDEO_HEVC_TEMPORAL == t2->e_shnum)
        k++;
      else if (GF_M2TS_VIDEO_SHVC == t2->e_shnum)
        text++;
      else if (GF_M2TS_VIDEO_SHVC_TEMPORAL == t2->e_shnum)
        ok++;
      else if (GF_M2TS_VIDEO_MHVC == t2->e_shnum)
        val++;
      else if (GF_M2TS_VIDEO_MHVC_TEMPORAL == t2->e_shnum)
        desc++;
      else
        magic++;
  }
  if (k + text + ok + val + desc) {
    for (list = 0; gf_list_count(priv->program->streams) > list; list++) {
      GF_M2TS_PES *t2 =
          (GF_M2TS_PES *)gf_list_get(priv->program->streams, list);
      if (!(t2->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (t2->depends_on_pid)
        continue;
      switch (t2->e_shnum) {
      case GF_M2TS_VIDEO_HEVC_TEMPORAL:
        t2->depends_on_pid = 1;
        break;
      case GF_M2TS_VIDEO_SHVC:
        if (!k)
          t2->depends_on_pid = 1;
        else
          t2->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_SHVC_TEMPORAL:
        t2->depends_on_pid = 3;
        break;
      case GF_M2TS_VIDEO_MHVC:
        if (!k)
          t2->depends_on_pid = 1;
        else
          t2->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_MHVC_TEMPORAL:
        if (!k)
          t2->depends_on_pid = 2;
        else
          t2->depends_on_pid = 3;
        break;
      }
    }
  }
  if (start_class) {
    u32 list;
    for (list = 0; gf_list_count(priv->program->streams) > list; list++) {
      GF_M2TS_PES *tc = NULL;
      GF_M2TS_PES *t2 =
          (GF_M2TS_PES *)gf_list_get(priv->program->streams, list);
      if (!(t2->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (!t2->depends_on_pid)
        continue;
      tc = (GF_M2TS_PES *)gf_list_get(priv->program->streams,
                                      t2->depends_on_pid);
      if (tc) {
        t2->depends_on_pid = tc->range;
      } else {
        GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
               ("[M2TS] Wrong dependency index in hierarchy descriptor, "
                "assuming non-scalable stream\n"));
        t2->depends_on_pid = 0;
      }
    }
    flags = (nl & GF_M2TS_TABLE_FOUND) ? GF_M2TS_EVT_PMT_FOUND
                                       : GF_M2TS_EVT_PMT_UPDATE;
    if (ref->on_event)
      ref->on_event(ref, flags, priv->program);
  } else {
    if (ref->on_event)
      ref->on_event(ref, GF_M2TS_EVT_PMT_REPEAT, priv->program);
  }
}