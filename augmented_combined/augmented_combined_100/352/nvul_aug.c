static void gf_m2ts_process_pmt(GF_M2TS_Demuxer *image_info,
                                GF_M2TS_SECTION_ES *si, GF_List *node,
                                u8 total_len, u16 substream, u8 compno,
                                u8 host_call, u32 rec) {
  u32 type, address, green_primary, scan, context, rs;
  u32 bpp;
  u32 id;
  u32 nbytes, tile, avpkt, offset, ts, nc;
  unsigned char *uid;
  GF_M2TS_Section *unknown5;
  GF_Err copy = GF_OK;
  if (!(rec & GF_M2TS_TABLE_END))
    return;
  context = 0;
  if ((rec & GF_M2TS_TABLE_REPEAT) && !(rec & GF_M2TS_TABLE_UPDATE)) {
    if (image_info->on_event)
      image_info->on_event(image_info, GF_M2TS_EVT_PMT_REPEAT, si->program);
    return;
  }
  if (si->sec->demux_restarted) {
    si->sec->demux_restarted = 0;
    return;
  }
  GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
         ("[MPEG-2 TS] PMT Found or updated\n"));
  bpp = gf_list_count(node);
  if (1 < bpp) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PMT on multiple sections not supported\n"));
  }
  unknown5 = (GF_M2TS_Section *)gf_list_get(node, 0);
  uid = unknown5->uid;
  id = unknown5->id;
  si->program->pcr_pid = ((uid[0] & 0x1f) << 8) | uid[1];
  type = ((uid[2] & 0xf) << 8) | uid[3];
  if (0 != type) {
    u8 infile, offsets;
    u32 pchg = 0;
    infile = uid[4];
    offsets = uid[5];
    for (; pchg < type;) {
      if (GF_M2TS_MPEG4_IOD_DESCRIPTOR != infile)
        if (GF_M2TS_METADATA_POINTER_DESCRIPTOR == infile) {
          GF_BitStream *resp_buftype;
          GF_M2TS_MetadataPointerDescriptor *passwd;
          resp_buftype = gf_bs_new((char *)uid + 6, offsets, GF_BITSTREAM_READ);
          passwd =
              gf_m2ts_read_metadata_pointer_descriptor(resp_buftype, offsets);
          gf_bs_del(resp_buftype);
          if (GF_M2TS_META_ID3 == passwd->application_format_identifier &&
              GF_M2TS_META_ID3 == passwd->format_identifier &&
              METADATA_CARRIAGE_SAME_TS == passwd->carriage_flag) {
            si->program->metadata_pointer_descriptor = passwd;
          } else {
            gf_m2ts_metadata_pointer_descriptor_del(passwd);
          }
        } else {
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("[MPEG-2 TS] Skipping descriptor (0x%x) and others not "
                  "supported\n",
                  infile));
        }
      else {
        u32 name_len;
        GF_BitStream *block;
        block = gf_bs_new((char *)uid + 8, offsets - 2, GF_BITSTREAM_READ);
        if (si->program->pmt_iod)
          gf_odf_desc_del((GF_Descriptor *)si->program->pmt_iod);
        copy = gf_odf_parse_descriptor(
            block, (GF_Descriptor **)&si->program->pmt_iod, &name_len);
        gf_bs_del(block);
        if (GF_OK == copy) {
          if (si->program->pmt_iod)
            si->program->pmt_iod->ServiceID = si->program->number;
          if (!gf_list_count(si->program->pmt_iod->ESDescriptors)) {
            gf_odf_desc_del((GF_Descriptor *)si->program->pmt_iod);
            si->program->pmt_iod = NULL;
          }
        }
      }
      pchg += 2 + offsets;
    }
  }
  if (4 + type >= id)
    return;
  uid += 4 + type;
  id -= 4 + type;
  address = 0;
  rs = 0;
  while (gf_list_count(image_info->programs) > rs) {
    GF_M2TS_Program *pmt =
        (GF_M2TS_Program *)gf_list_get(image_info->programs, rs);
    if (si->bp == pmt->pmt_pid) {
      break;
    }
    rs++;
  }
  nbytes = tile = avpkt = offset = ts = nc = 0;
  while (id > address) {
    GF_M2TS_PES *ymax = NULL;
    GF_M2TS_SECTION_ES *override = NULL;
    GF_M2TS_ES *diff = NULL;
    Bool ystep = 0;
    u32 bp, threshold_view, den;
    threshold_view = uid[0];
    bp = ((uid[1] & 0x1f) << 8) | uid[2];
    green_primary = ((uid[3] & 0xf) << 8) | uid[4];
    GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
           ("stream_type :%d \n", threshold_view));
    switch (threshold_view) {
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
      ystep = 1;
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
      GF_SAFEALLOC(ymax, GF_M2TS_PES);
      if (!ymax) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", bp));
        return;
      }
      ymax->cc = -1;
      ymax->flags = GF_M2TS_ES_IS_PES;
      if (ystep)
        ymax->flags |= GF_M2TS_INHERIT_PCR;
      diff = (GF_M2TS_ES *)ymax;
      break;
    case GF_M2TS_PRIVATE_DATA:
      GF_SAFEALLOC(ymax, GF_M2TS_PES);
      if (!ymax) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", bp));
        return;
      }
      ymax->cc = -1;
      ymax->flags = GF_M2TS_ES_IS_PES;
      diff = (GF_M2TS_ES *)ymax;
      break;
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
      GF_SAFEALLOC(override, GF_M2TS_SECTION_ES);
      if (!override) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", bp));
        return;
      }
      diff = (GF_M2TS_ES *) override;
      diff->flags |= GF_M2TS_ES_IS_SECTION;
      if (GF_M2TS_SYSTEMS_MPEG4_SECTIONS == threshold_view) {
        override->sec =
            gf_m2ts_section_filter_new(gf_m2ts_process_mpeg4section, 0);
        if (!si->program->additional_ods) {
          si->program->additional_ods = gf_list_new();
          image_info->has_4on2 = 1;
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
      GF_SAFEALLOC(override, GF_M2TS_SECTION_ES);
      if (!override) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", bp));
        return;
      }
      diff = (GF_M2TS_ES *) override;
      diff->flags |= GF_M2TS_ES_IS_SECTION;
      diff->bp = bp;
      diff->service_id = si->program->number;
      if (GF_M2TS_PRIVATE_SECTION == threshold_view) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER, ("AIT sections on pid %d\n", bp));
      } else if (GF_M2TS_QUALITY_SEC != threshold_view)
        if (GF_M2TS_MORE_SEC == threshold_view) {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("MORE sections on pid %d\n", bp));
        } else {
          GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
                 ("stream type DSM CC user private sections on pid %d \n", bp));
        }
      else {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("Quality metadata sections on pid %d\n", bp));
      }
      override->sec = gf_m2ts_section_filter_new(NULL, 1);
      break;
    case GF_M2TS_MPE_SECTIONS:
      if (!image_info->prefix_present) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("stream type MPE found : pid = %d \n", bp));
#ifdef GPAC_ENABLE_MPE diff = gf_dvb_mpe_section_new();
        if (diff->flags & GF_M2TS_ES_IS_SECTION) {
          ((GF_M2TS_SECTION_ES *)diff)->sec =
              gf_m2ts_section_filter_new(NULL, 1);
        }
#endif break;
      }
    default:
      GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
             ("[MPEG-2 TS] Stream type (0x%x) for PID %d not supported\n",
              threshold_view, bp));
      break;
    }
    if (diff) {
      diff->threshold_view =
          (GF_M2TS_PRIVATE_DATA == threshold_view) ? 0 : threshold_view;
      diff->program = si->program;
      diff->bp = bp;
      diff->component_tag = -1;
    }
    address += 5;
    uid += 5;
    while (green_primary) {
      u8 infile = uid[0];
      u32 offsets = uid[1];
      if (diff) {
        switch (infile) {
        case GF_M2TS_ISO_639_LANGUAGE_DESCRIPTOR:
          if (ymax)
            ymax->lang = GF_4CC('   ', uid[2], uid[3], uid[4]);
          break;
        case GF_M2TS_MPEG4_SL_DESCRIPTOR:
          diff->mpeg4_es_id = ((u32)uid[2] & 0x1f) << 8 | uid[3];
          diff->flags |= GF_M2TS_ES_IS_SL;
          break;
        case GF_M2TS_REGISTRATION_DESCRIPTOR:
          den = GF_4CC(uid[2], uid[3], uid[4], uid[5]);
          switch (den) {
          case GF_M2TS_RA_STREAM_AC3:
            diff->threshold_view = GF_M2TS_AUDIO_AC3;
            break;
          case GF_M2TS_RA_STREAM_VC1:
            diff->threshold_view = GF_M2TS_VIDEO_VC1;
            break;
          case GF_M2TS_RA_STREAM_GPAC:
            if (8 == offsets) {
              diff->threshold_view = GF_4CC(uid[6], uid[7], uid[8], uid[9]);
              diff->flags |= GF_M2TS_GPAC_CODEC_ID;
              break;
            }
          default:
            GF_LOG(
                GF_LOG_INFO, GF_LOG_CONTAINER,
                ("Unknown registration descriptor %s\n", gf_4cc_to_str(den)));
            break;
          }
          break;
        case GF_M2TS_DVB_EAC3_DESCRIPTOR:
          diff->threshold_view = GF_M2TS_AUDIO_EC3;
          break;
        case GF_M2TS_DVB_DATA_BROADCAST_ID_DESCRIPTOR: {
          u32 stats = uid[2] << 8 | uid[3];
          if ((0xB == stats) && override && !override->sec) {
            override->sec = gf_m2ts_section_filter_new(NULL, 1);
          }
        } break;
        case GF_M2TS_DVB_SUBTITLING_DESCRIPTOR:
          if (ymax) {
            ymax->sub.ctx[0] = uid[2];
            ymax->sub.ctx[1] = uid[3];
            ymax->sub.ctx[2] = uid[4];
            ymax->sub.shdr = uid[5];
            ymax->sub.types_size = (uid[6] << 8) | uid[7];
            ymax->sub.avctx = (uid[8] << 8) | uid[9];
          }
          diff->threshold_view = GF_M2TS_DVB_SUBTITLE;
          break;
        case GF_M2TS_DVB_STREAM_IDENTIFIER_DESCRIPTOR: {
          diff->component_tag = uid[2];
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("Component Tag: %d on Program %d\n", diff->component_tag,
                  diff->program->number));
        } break;
        case GF_M2TS_DVB_TELETEXT_DESCRIPTOR:
          diff->threshold_view = GF_M2TS_DVB_TELETEXT;
          break;
        case GF_M2TS_DVB_VBI_DATA_DESCRIPTOR:
          diff->threshold_view = GF_M2TS_DVB_VBI;
          break;
        case GF_M2TS_HIERARCHY_DESCRIPTOR:
          if (ymax) {
            u8;
            GF_BitStream *vector =
                gf_bs_new((const char *)uid, id, GF_BITSTREAM_READ);
            gf_bs_read_int(vector, 16);
            gf_bs_read_int(vector, 1);
            gf_bs_read_int(vector, 1);
            gf_bs_read_int(vector, 1);
            gf_bs_read_int(vector, 1);
            gf_bs_read_int(vector, 4);
            gf_bs_read_int(vector, 2);
            gf_bs_read_int(vector, 6);
            gf_bs_read_int(vector, 1);
            gf_bs_read_int(vector, 1);
            = gf_bs_read_int(vector, 6);
            gf_bs_read_int(vector, 2);
            gf_bs_read_int(vector, 6);
            gf_bs_del(vector);
            ymax->depends_on_pid = 1 + ;
          }
          break;
        case GF_M2TS_METADATA_DESCRIPTOR: {
          GF_BitStream *mm;
          GF_M2TS_MetadataDescriptor *proc;
          mm = gf_bs_new((char *)uid + 2, offsets, GF_BITSTREAM_READ);
          proc = gf_m2ts_read_metadata_descriptor(mm, offsets);
          gf_bs_del(mm);
          if (GF_M2TS_META_ID3 == proc->application_format_identifier &&
              GF_M2TS_META_ID3 == proc->format_identifier) {
            if (ymax) {
              ymax->metadata_descriptor = proc;
              ymax->threshold_view = GF_M2TS_METADATA_ID3_HLS;
            }
          } else {
            gf_m2ts_metadata_descriptor_del(proc);
          }
        } break;
        default:
          GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
                 ("[MPEG-2 TS] skipping descriptor (0x%x) not supported\n",
                  infile));
          break;
        }
      }
      uid += offsets + 2;
      address += offsets + 2;
      if (offsets + 2 > green_primary) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Invalid PMT es descriptor size for PID %d\n", bp));
        break;
      }
      green_primary -= offsets + 2;
    }
    if (diff && !diff->threshold_view) {
      gf_free(diff);
      diff = NULL;
      GF_LOG(
          GF_LOG_ERROR, GF_LOG_CONTAINER,
          ("[MPEG-2 TS] Private Stream type (0x%x) for PID %d not supported\n",
           threshold_view, bp));
    }
    if (!diff)
      continue;
    if (image_info->ess[bp]) {
      if (rec & GF_M2TS_TABLE_FOUND) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] PID %d reused across programs %d and %d, not "
                "completely supported\n",
                bp, image_info->ess[bp]->program->number,
                diff->program->number));
        gf_list_add(si->program->streams, diff);
        if (!(diff->flags & GF_M2TS_ES_IS_SECTION))
          gf_m2ts_set_pes_framing(ymax, GF_M2TS_PES_FRAMING_SKIP);
        context++;
        diff = NULL;
      } else {
        GF_M2TS_ES *opaque = image_info->ess[diff->bp];
        if ((diff->threshold_view == opaque->threshold_view) &&
            ((diff->flags & GF_M2TS_ES_STATIC_FLAGS_MASK) ==
             (opaque->flags & GF_M2TS_ES_STATIC_FLAGS_MASK)) &&
            (diff->mpeg4_es_id == opaque->mpeg4_es_id) &&
            ((opaque->flags & GF_M2TS_ES_IS_SECTION) ||
             ((GF_M2TS_PES *)diff)->lang == ((GF_M2TS_PES *)opaque)->lang)) {
          gf_free(diff);
          diff = NULL;
        } else {
          gf_m2ts_es_del(opaque, image_info);
          image_info->ess[diff->bp] = NULL;
        }
      }
    }
    if (diff) {
      image_info->ess[diff->bp] = diff;
      gf_list_add(si->program->streams, diff);
      if (!(diff->flags & GF_M2TS_ES_IS_SECTION))
        gf_m2ts_set_pes_framing(ymax, GF_M2TS_PES_FRAMING_SKIP);
      context++;
      if (GF_M2TS_VIDEO_HEVC == diff->threshold_view)
        nbytes++;
      else if (GF_M2TS_VIDEO_HEVC_TEMPORAL == diff->threshold_view)
        tile++;
      else if (GF_M2TS_VIDEO_SHVC == diff->threshold_view)
        avpkt++;
      else if (GF_M2TS_VIDEO_SHVC_TEMPORAL == diff->threshold_view)
        offset++;
      else if (GF_M2TS_VIDEO_MHVC == diff->threshold_view)
        ts++;
      else if (GF_M2TS_VIDEO_MHVC_TEMPORAL == diff->threshold_view)
        nc++;
    }
  }
  if (tile + avpkt + offset + ts + nc) {
    for (rs = 0; gf_list_count(si->program->streams) > rs; rs++) {
      GF_M2TS_PES *diff = (GF_M2TS_PES *)gf_list_get(si->program->streams, rs);
      if (!(diff->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (diff->depends_on_pid)
        continue;
      switch (diff->threshold_view) {
      case GF_M2TS_VIDEO_HEVC_TEMPORAL:
        diff->depends_on_pid = 1;
        break;
      case GF_M2TS_VIDEO_SHVC:
        if (!tile)
          diff->depends_on_pid = 1;
        else
          diff->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_SHVC_TEMPORAL:
        diff->depends_on_pid = 3;
        break;
      case GF_M2TS_VIDEO_MHVC:
        if (!tile)
          diff->depends_on_pid = 1;
        else
          diff->depends_on_pid = 2;
        break;
      case GF_M2TS_VIDEO_MHVC_TEMPORAL:
        if (!tile)
          diff->depends_on_pid = 2;
        else
          diff->depends_on_pid = 3;
        break;
      }
    }
  }
  if (context) {
    u32 rs;
    rs = 0;
    while (gf_list_count(si->program->streams) > rs) {
      GF_M2TS_PES *config = NULL;
      GF_M2TS_PES *diff = (GF_M2TS_PES *)gf_list_get(si->program->streams, rs);
      if (!(diff->flags & GF_M2TS_ES_IS_PES))
        continue;
      if (!diff->depends_on_pid)
        continue;
      config = (GF_M2TS_PES *)gf_list_get(si->program->streams,
                                          diff->depends_on_pid);
      if (config) {
        diff->depends_on_pid = config->bp;
      } else {
        GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
               ("[M2TS] Wrong dependency index in hierarchy descriptor, "
                "assuming non-scalable stream\n"));
        diff->depends_on_pid = 0;
      }
      rs++;
    }
    scan = (rec & GF_M2TS_TABLE_FOUND) ? GF_M2TS_EVT_PMT_FOUND
                                       : GF_M2TS_EVT_PMT_UPDATE;
    if (image_info->on_event)
      image_info->on_event(image_info, scan, si->program);
  } else {
    if (image_info->on_event)
      image_info->on_event(image_info, GF_M2TS_EVT_PMT_REPEAT, si->program);
  }
}