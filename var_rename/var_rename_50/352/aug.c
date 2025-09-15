static void gf_m2ts_process_pmt(GF_M2TS_Demuxer *ts,
                                GF_M2TS_SECTION_ES *str_type, GF_List *sections,
                                u8 table_id, u16 tag_value, u8 option,
                                u8 position, u32 status) {
  u32 info_length, pos, avpkt, req, nb_es, name;
  u32 col;
  u32 data_size;
  u32 nb_hevc, client, nb_shvc, text, nb_mhvc, scan;
  unsigned char *chunk;
  GF_M2TS_Section *section;
  GF_Err e = GF_OK; /*wait for the last section */
  if (!(status & GF_M2TS_TABLE_END))
    return;
  nb_es = 0; /*skip if already received but no update detected (eg same data) */
  if ((status & GF_M2TS_TABLE_REPEAT) && !(status & GF_M2TS_TABLE_UPDATE)) {
    if (ts->on_event)
      ts->on_event(ts, GF_M2TS_EVT_PMT_REPEAT, str_type->program);
    return;
  }
  if (str_type->sec->demux_restarted) {
    str_type->sec->demux_restarted = 0;
    return;
  }
  GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
         ("[MPEG-2 TS] PMT Found or updated\n"));
  col = gf_list_count(sections);
  if (col > 1) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PMT on multiple sections not supported\n"));
  }
  section = (GF_M2TS_Section *)gf_list_get(sections, 0);
  chunk = section->chunk;
  data_size = section->data_size;
  str_type->program->pcr_pid = ((chunk[0] & 0x1f) << 8) | chunk[1];
  info_length = ((chunk[2] & 0xf) << 8) | chunk[3];
  if (info_length != 0) { /* ...Read Descriptors ... */
    u8 photometric, len;
    u32 first_loop_len = 0;
    photometric = chunk[4];
    len = chunk[5];
    while (info_length > first_loop_len) {
      if (photometric == GF_M2TS_MPEG4_IOD_DESCRIPTOR) {
        u32 sa;
        GF_BitStream *start;
        start = gf_bs_new((char *)chunk + 8, len - 2, GF_BITSTREAM_READ);
        if (str_type->program->pmt_iod)
          gf_odf_desc_del((GF_Descriptor *)str_type->program->pmt_iod);
        e = gf_odf_parse_descriptor(
            start, (GF_Descriptor **)&str_type->program->pmt_iod, &sa);
        gf_bs_del(start);
        if (e ==
            GF_OK) { /*remember program number for service/program selection*/
          if (str_type->program->pmt_iod)
            str_type->program->pmt_iod->ServiceID =
                str_type->program
                    ->number; /*if empty IOD (freebox case), discard it and use
                                 dynamic declaration of object*/
          if (!gf_list_count(str_type->program->pmt_iod->ESDescriptors)) {
            gf_odf_desc_del((GF_Descriptor *)str_type->program->pmt_iod);
            str_type->program->pmt_iod = NULL;
          }
        }
      } else if (photometric == GF_M2TS_METADATA_POINTER_DESCRIPTOR) {
        GF_BitStream *metadatapd_bs;
        GF_M2TS_MetadataPointerDescriptor *metapd;
        metadatapd_bs = gf_bs_new((char *)chunk + 6, len, GF_BITSTREAM_READ);
        metapd = gf_m2ts_read_metadata_pointer_descriptor(metadatapd_bs, len);
        gf_bs_del(metadatapd_bs);
        if (metapd->application_format_identifier == GF_M2TS_META_ID3 &&
            metapd->format_identifier == GF_M2TS_META_ID3 &&
            metapd->carriage_flag ==
                METADATA_CARRIAGE_SAME_TS) { /*HLS ID3 Metadata */
          str_type->program->metadata_pointer_descriptor = metapd;
        } else { /* don't know what to do with it for now, delete */
          gf_m2ts_metadata_pointer_descriptor_del(metapd);
        }
      } else {
        GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Skipping descriptor (0x%x) and others not "
                "supported\n",
                photometric));
      }
      first_loop_len += 2 + len;
    }
  }
  if (data_size <= 4 + info_length)
    return;
  chunk += 4 + info_length;
  data_size -= 4 + info_length;
  pos = 0; /* count de number of program related PMT received */
  for (name = 0; name < gf_list_count(ts->programs); name++) {
    GF_M2TS_Program *scanline =
        (GF_M2TS_Program *)gf_list_get(ts->programs, name);
    if (scanline->pmt_pid == str_type->pid) {
      break;
    }
  }
  nb_hevc = client = nb_shvc = text = nb_mhvc = scan = 0;
  while (pos < data_size) {
    GF_M2TS_PES *pes = NULL;
    GF_M2TS_SECTION_ES *ses = NULL;
    GF_M2TS_ES *vda_next = NULL;
    Bool pb = 0;
    u32 pid, x1, mm;
    x1 = chunk[0];
    pid = ((chunk[1] & 0x1f) << 8) | chunk[2];
    avpkt = ((chunk[3] & 0xf) << 8) | chunk[4];
    GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("stream_type :%d \n", x1));
    switch (x1) { /* PES */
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
      pb = 1;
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
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", pid));
        return;
      }
      pes->cc = -1;
      pes->flags = GF_M2TS_ES_IS_PES;
      if (pb)
        pes->flags |= GF_M2TS_INHERIT_PCR;
      vda_next = (GF_M2TS_ES *)pes;
      break;
    case GF_M2TS_PRIVATE_DATA:
      GF_SAFEALLOC(pes, GF_M2TS_PES);
      if (!pes) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", pid));
        return;
      }
      pes->cc = -1;
      pes->flags = GF_M2TS_ES_IS_PES;
      vda_next = (GF_M2TS_ES *)pes;
      break; /* Sections */
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
      GF_SAFEALLOC(ses, GF_M2TS_SECTION_ES);
      if (!ses) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", pid));
        return;
      }
      vda_next = (GF_M2TS_ES *)ses;
      vda_next->flags |= GF_M2TS_ES_IS_SECTION;   /* carriage of ISO_IEC_14496
                                                     data in sections */
      if (x1 == GF_M2TS_SYSTEMS_MPEG4_SECTIONS) { /*MPEG-4 sections need to be
fully checked: if one section is lost, this means we lost one SL packet in the
AU so we must wait for the complete section again*/
        ses->sec = gf_m2ts_section_filter_new(gf_m2ts_process_mpeg4section,
                                              0); /*create OD container*/
        if (!str_type->program->additional_ods) {
          str_type->program->additional_ods = gf_list_new();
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
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", pid));
        return;
      }
      vda_next = (GF_M2TS_ES *)ses;
      vda_next->flags |= GF_M2TS_ES_IS_SECTION;
      vda_next->pid = pid;
      vda_next->service_id = str_type->program->number;
      if (x1 == GF_M2TS_PRIVATE_SECTION) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("AIT sections on pid %d\n", pid));
      } else if (x1 == GF_M2TS_QUALITY_SEC) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("Quality metadata sections on pid %d\n", pid));
      } else if (x1 == GF_M2TS_MORE_SEC) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("MORE sections on pid %d\n", pid));
      } else {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("stream type DSM CC user private sections on pid %d \n", pid));
      } /* NULL means: trigger the call to on_event with DVB_GENERAL type and
           the raw section as payload */
      ses->sec = gf_m2ts_section_filter_new(
          NULL,
          1); // ses->sec->service_id = pmt->program->number; break ; case
              // GF_M2TS_MPE_SECTIONS : if ( ! ts -> prefix_present ) { GF_LOG (
              // GF_LOG_INFO , GF_LOG_CONTAINER , ( "stream type MPE found : pid
              // = %d \n" , pid ) ) ; #ifdef GPAC_ENABLE_MPE vda_next =
              // gf_dvb_mpe_section_new ( ) ; if ( vda_next -> flags &
              // GF_M2TS_ES_IS_SECTION ) { /* NULL means: trigger the call to
              // on_event with DVB_GENERAL type and the raw section as payload
              // */ ( ( GF_M2TS_SECTION_ES * ) vda_next ) -> sec =
              // gf_m2ts_section_filter_new ( NULL , 1 ) ; } #endif break ; }
              // default : GF_LOG ( GF_LOG_WARNING , GF_LOG_CONTAINER , (
              // "[MPEG-2 TS] Stream type (0x%x) for PID %d not supported\n" ,
              // x1 , pid ) ) ; //GF_LOG(/*GF_LOG_WARNING*/GF_LOG_ERROR,
              // GF_LOG_CONTAINER, ("[MPEG-2 TS] Stream type (0x%x) for PID %d
              // not supported\n", stream_type, pid ) ); break ; } if ( vda_next
              // ) { vda_next -> x1 = ( x1 == GF_M2TS_PRIVATE_DATA ) ? 0 : x1 ;
              // vda_next -> program = str_type -> program ; vda_next -> pid =
              // pid ; vda_next -> component_tag = -1 ; } pos += 5 ; chunk += 5
              // ; while ( avpkt ) { u8 photometric = chunk [ 0 ] ; u32 len =
              // chunk [ 1 ] ; if ( vda_next ) { switch ( photometric ) { case
              // GF_M2TS_ISO_639_LANGUAGE_DESCRIPTOR : if ( pes ) pes -> lang =
              // GF_4CC ( ' ' , chunk [ 2 ] , chunk [ 3 ] , chunk [ 4 ] ) ;
              // break ; case GF_M2TS_MPEG4_SL_DESCRIPTOR : vda_next ->
              // mpeg4_es_id = ( ( u32 ) chunk [ 2 ] & 0x1f ) << 8 | chunk [ 3 ]
              // ; vda_next -> flags |= GF_M2TS_ES_IS_SL ; break ; case
              // GF_M2TS_REGISTRATION_DESCRIPTOR : mm = GF_4CC ( chunk [ 2 ] ,
              // chunk [ 3 ] , chunk [ 4 ] , chunk [ 5 ] ) ; /*cf
              // http://www.smpte-ra.org/mpegreg/mpegreg.html*/ switch ( mm ) {
              // case GF_M2TS_RA_STREAM_AC3 : vda_next -> x1 = GF_M2TS_AUDIO_AC3
              // ; break ; case GF_M2TS_RA_STREAM_VC1 : vda_next -> x1 =
              // GF_M2TS_VIDEO_VC1 ; break ; case GF_M2TS_RA_STREAM_GPAC : if (
              // len == 8 ) { vda_next -> x1 = GF_4CC ( chunk [ 6 ] , chunk [ 7
              // ] , chunk [ 8 ] , chunk [ 9 ] ) ; vda_next -> flags |=
              // GF_M2TS_GPAC_CODEC_ID ; break ; } default : GF_LOG (
              // GF_LOG_INFO , GF_LOG_CONTAINER , ( "Unknown registration
              // descriptor %s\n" , gf_4cc_to_str ( mm ) ) ) ; break ; } break ;
              // case GF_M2TS_DVB_EAC3_DESCRIPTOR : vda_next -> x1 =
              // GF_M2TS_AUDIO_EC3 ; break ; case
              // GF_M2TS_DVB_DATA_BROADCAST_ID_DESCRIPTOR : { u32 id = chunk [ 2
              // ] << 8 | chunk [ 3 ] ; if ( ( id == 0xB ) && ses && ! ses ->
              // sec ) { ses -> sec = gf_m2ts_section_filter_new ( NULL , 1 ) ;
              // } } break ; case GF_M2TS_DVB_SUBTITLING_DESCRIPTOR : if ( pes )
              // { pes -> sub . str_start [ 0 ] = chunk [ 2 ] ; pes -> sub .
              // str_start [ 1 ] = chunk [ 3 ] ; pes -> sub . str_start [ 2 ] =
              // chunk [ 4 ] ; pes -> sub . type = chunk [ 5 ] ; pes -> sub .
              // composition_page_id = ( chunk [ 6 ] << 8 ) | chunk [ 7 ] ; pes
              // -> sub . ancillary_page_id = ( chunk [ 8 ] << 8 ) | chunk [ 9 ]
              // ; } vda_next -> x1 = GF_M2TS_DVB_SUBTITLE ; break ; case
              // GF_M2TS_DVB_STREAM_IDENTIFIER_DESCRIPTOR : { vda_next ->
              // component_tag = chunk [ 2 ] ; GF_LOG ( GF_LOG_DEBUG ,
              // GF_LOG_CONTAINER , ( "Component Tag: %d on Program %d\n" ,
              // vda_next -> component_tag , vda_next -> program -> number ) ) ;
              // } break ; case GF_M2TS_DVB_TELETEXT_DESCRIPTOR : vda_next -> x1
              // = GF_M2TS_DVB_TELETEXT ; break ; case
              // GF_M2TS_DVB_VBI_DATA_DESCRIPTOR : vda_next -> x1 =
              // GF_M2TS_DVB_VBI ; break ; case GF_M2TS_HIERARCHY_DESCRIPTOR :
              // if ( pes ) { u8 rpx ; GF_BitStream * image2 = gf_bs_new ( (
              // const char * ) chunk , data_size , GF_BITSTREAM_READ ) ; /*u32
              // skip = */ gf_bs_read_int ( image2 , 16 ) ; /*u8 res1 = */
              // gf_bs_read_int ( image2 , 1 ) ; /*u8 temp_scal = */
              // gf_bs_read_int ( image2 , 1 ) ; /*u8 spatial_scal = */
              // gf_bs_read_int ( image2 , 1 ) ; /*u8 quality_scal = */
              // gf_bs_read_int ( image2 , 1 ) ; /*u8 hierarchy_type = */
              // gf_bs_read_int ( image2 , 4 ) ; /*u8 res2 = */ gf_bs_read_int (
              // image2 , 2 ) ; /*u8 hierarchy_layer_index = */ gf_bs_read_int (
              // image2 , 6 ) ; /*u8 tref_not_present = */ gf_bs_read_int (
              // image2 , 1 ) ; /*u8 res3 = */ gf_bs_read_int ( image2 , 1 ) ;
              // rpx = gf_bs_read_int ( image2 , 6 ) ; /*u8 res4 = */
              // gf_bs_read_int ( image2 , 2 ) ; /*u8 hierarchy_channel = */
              // gf_bs_read_int ( image2 , 6 ) ; gf_bs_del ( image2 ) ; pes ->
              // depends_on_pid = 1 + rpx ; } break ; case
              // GF_M2TS_METADATA_DESCRIPTOR : { GF_BitStream * pixel_info ;
              // GF_M2TS_MetadataDescriptor * bits_per_pixel ; pixel_info =
              // gf_bs_new ( ( char * ) chunk + 2 , len , GF_BITSTREAM_READ ) ;
              // bits_per_pixel = gf_m2ts_read_metadata_descriptor ( pixel_info
              // , len ) ; gf_bs_del ( pixel_info ) ; if ( bits_per_pixel ->
              // application_format_identifier == GF_M2TS_META_ID3 &&
              // bits_per_pixel -> format_identifier == GF_M2TS_META_ID3 ) {
              // /*HLS ID3 Metadata */ if ( pes ) { pes -> metadata_descriptor =
              // bits_per_pixel ; pes -> x1 = GF_M2TS_METADATA_ID3_HLS ; } }
              // else { /* don't know what to do with it for now, delete */
              // gf_m2ts_metadata_descriptor_del ( bits_per_pixel ) ; } } break
              // ; default : GF_LOG ( GF_LOG_DEBUG , GF_LOG_CONTAINER , (
              // "[MPEG-2 TS] skipping descriptor (0x%x) not supported\n" ,
              // photometric ) ) ; break ; } } chunk += len + 2 ; pos += len + 2
              // ; if ( avpkt < len + 2 ) { GF_LOG ( GF_LOG_ERROR ,
              // GF_LOG_CONTAINER , ( "[MPEG-2 TS] Invalid PMT es descriptor
              // size for PID %d\n" , pid ) ) ; break ; } avpkt -= len + 2 ; }
              // if ( vda_next && ! vda_next -> x1 ) { gf_free ( vda_next ) ;
              // vda_next = NULL ; GF_LOG ( GF_LOG_ERROR , GF_LOG_CONTAINER , (
              // "[MPEG-2 TS] Private Stream type (0x%x) for PID %d not
              // supported\n" , x1 , pid ) ) ; } if ( ! vda_next ) continue ; if
              // ( ts -> ess [ pid ] ) { //this is component reuse across
              // programs, overwrite the previously declared stream ... if (
              // status & GF_M2TS_TABLE_FOUND ) { GF_LOG ( GF_LOG_INFO ,
              // GF_LOG_CONTAINER , ( "[MPEG-2 TS] PID %d reused across programs
              // %d and %d, not completely supported\n" , pid , ts -> ess [ pid
              // ] -> program -> number , vda_next -> program -> number ) ) ;
              // //add stream to program but don't reassign the pid table until
              // the stream is playing (>GF_M2TS_PES_FRAMING_SKIP) gf_list_add (
              // str_type -> program -> streams , vda_next ) ; if ( ! ( vda_next
              // -> flags & GF_M2TS_ES_IS_SECTION ) ) gf_m2ts_set_pes_framing (
              // pes , GF_M2TS_PES_FRAMING_SKIP ) ; nb_es ++ ; //skip assignment
              // below vda_next = NULL ; } /*watchout for pmt update - FIXME
              // this likely won't work in most cases*/ else { GF_M2TS_ES * o_es
              // = ts -> ess [ vda_next -> pid ] ; if ( ( o_es -> x1 == vda_next
              // -> x1 ) && ( ( o_es -> flags & GF_M2TS_ES_STATIC_FLAGS_MASK )
              // == ( vda_next -> flags & GF_M2TS_ES_STATIC_FLAGS_MASK ) ) && (
              // o_es -> mpeg4_es_id == vda_next -> mpeg4_es_id ) && ( ( o_es ->
              // flags & GF_M2TS_ES_IS_SECTION ) || ( ( GF_M2TS_PES * ) o_es )
              // -> lang == ( ( GF_M2TS_PES * ) vda_next ) -> lang ) ) { gf_free
              // ( vda_next ) ; vda_next = NULL ; } else { gf_m2ts_es_del ( o_es
              // , ts ) ; ts -> ess [ vda_next -> pid ] = NULL ; } } } if (
              // vda_next ) { ts -> ess [ vda_next -> pid ] = vda_next ;
              // gf_list_add ( str_type -> program -> streams , vda_next ) ; if
              // ( ! ( vda_next -> flags & GF_M2TS_ES_IS_SECTION ) )
              // gf_m2ts_set_pes_framing ( pes , GF_M2TS_PES_FRAMING_SKIP ) ;
              // nb_es ++ ; } if ( vda_next -> x1 == GF_M2TS_VIDEO_HEVC )
              // nb_hevc ++ ; else if ( vda_next -> x1 ==
              // GF_M2TS_VIDEO_HEVC_TEMPORAL ) client ++ ; else if ( vda_next ->
              // x1 == GF_M2TS_VIDEO_SHVC ) nb_shvc ++ ; else if ( vda_next ->
              // x1 == GF_M2TS_VIDEO_SHVC_TEMPORAL ) text ++ ; else if (
              // vda_next -> x1 == GF_M2TS_VIDEO_MHVC ) nb_mhvc ++ ; else if (
              // vda_next -> x1 == GF_M2TS_VIDEO_MHVC_TEMPORAL ) scan ++ ; }
              // //Table 2-139, implied hierarchy indexes if ( client + nb_shvc
              // + text + nb_mhvc + scan ) { for ( name = 0 ; name <
              // gf_list_count ( str_type -> program -> streams ) ; name ++ ) {
              // GF_M2TS_PES * vda_next = ( GF_M2TS_PES * ) gf_list_get (
              // str_type -> program -> streams , name ) ; if ( ! ( vda_next ->
              // flags & GF_M2TS_ES_IS_PES ) ) continue ; if ( vda_next ->
              // depends_on_pid ) continue ; switch ( vda_next -> x1 ) { case
              // GF_M2TS_VIDEO_HEVC_TEMPORAL : vda_next -> depends_on_pid = 1 ;
              // break ; case GF_M2TS_VIDEO_SHVC : if ( ! client ) vda_next ->
              // depends_on_pid = 1 ; else vda_next -> depends_on_pid = 2 ;
              // break ; case GF_M2TS_VIDEO_SHVC_TEMPORAL : vda_next ->
              // depends_on_pid = 3 ; break ; case GF_M2TS_VIDEO_MHVC : if ( !
              // client ) vda_next -> depends_on_pid = 1 ; else vda_next ->
              // depends_on_pid = 2 ; break ; case GF_M2TS_VIDEO_MHVC_TEMPORAL :
              // if ( ! client ) vda_next -> depends_on_pid = 2 ; else vda_next
              // -> depends_on_pid = 3 ; break ; } } } if ( nb_es ) { u32 name ;
              // //translate hierarchy descriptors indexes into PIDs - check
              // whether the PMT-index rules are the same for HEVC for ( name =
              // 0 ; name < gf_list_count ( str_type -> program -> streams ) ;
              // name ++ ) { GF_M2TS_PES * ok = NULL ; GF_M2TS_PES * vda_next =
              // ( GF_M2TS_PES * ) gf_list_get ( str_type -> program -> streams
              // , name ) ; if ( ! ( vda_next -> flags & GF_M2TS_ES_IS_PES ) )
              // continue ; if ( ! vda_next -> depends_on_pid ) continue ;
              // //fixeme we are not always assured that hierarchy_layer_index
              // matches the stream index... //+1 is because our first stream is
              // the PMT ok = ( GF_M2TS_PES * ) gf_list_get ( str_type ->
              // program -> streams , vda_next -> depends_on_pid ) ; if ( ok ) {
              // vda_next -> depends_on_pid = ok -> pid ; } else { GF_LOG (
              // GF_LOG_WARNING , GF_LOG_CONTAINER , ( "[M2TS] Wrong dependency
              // index in hierarchy descriptor, assuming non-scalable stream\n"
              // ) ) ; vda_next -> depends_on_pid = 0 ; } } req = ( status &
              // GF_M2TS_TABLE_FOUND ) ? GF_M2TS_EVT_PMT_FOUND :
              // GF_M2TS_EVT_PMT_UPDATE ; if ( ts -> on_event ) ts -> on_event (
              // ts , req , str_type -> program ) ; } else { /* if we found no
              // new ES it's simply a repeat of the PMT */ if ( ts -> on_event )
              // ts -> on_event ( ts , GF_M2TS_EVT_PMT_REPEAT , str_type ->
              // program ) ; } }