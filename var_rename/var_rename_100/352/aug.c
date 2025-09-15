static void gf_m2ts_process_pmt(GF_M2TS_Demuxer *ic, GF_M2TS_SECTION_ES *client,
                                GF_List *need, u8 opt, u16 port, u8 af, u8 copy,
                                u32 file) {
  u32 col, p_manager, start, image_view, magick_restrict, traits;
  u32 gb;
  u32 indexes;
  u32 idx, offs, host_call, cid, zfree, uid;
  unsigned char *substrs;
  GF_M2TS_Section *range;
  GF_Err height = GF_OK; /*wait for the last section */
  if (!(file & GF_M2TS_TABLE_END))
    return;
  magick_restrict =
      0; /*skip if already received but no update detected (eg same data) */
  if ((file & GF_M2TS_TABLE_REPEAT) && !(file & GF_M2TS_TABLE_UPDATE)) {
    if (ic->on_event)
      ic->on_event(ic, GF_M2TS_EVT_PMT_REPEAT, client->program);
    return;
  }
  if (client->sec->demux_restarted) {
    client->sec->demux_restarted = 0;
    return;
  }
  GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
         ("[MPEG-2 TS] PMT Found or updated\n"));
  gb = gf_list_count(need);
  if (gb > 1) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PMT on multiple sections not supported\n"));
  }
  range = (GF_M2TS_Section *)gf_list_get(need, 0);
  substrs = range->substrs;
  indexes = range->indexes;
  client->program->pcr_pid = ((substrs[0] & 0x1f) << 8) | substrs[1];
  col = ((substrs[2] & 0xf) << 8) | substrs[3];
  if (col != 0) { /* ...Read Descriptors ... */
    u8 pos, settings;
    u32 separate = 0;
    pos = substrs[4];
    settings = substrs[5];
    while (col > separate) {
      if (pos == GF_M2TS_MPEG4_IOD_DESCRIPTOR) {
        u32 ss;
        GF_BitStream *last;
        last = gf_bs_new((char *)substrs + 8, settings - 2, GF_BITSTREAM_READ);
        if (client->program->pmt_iod)
          gf_odf_desc_del((GF_Descriptor *)client->program->pmt_iod);
        height = gf_odf_parse_descriptor(
            last, (GF_Descriptor **)&client->program->pmt_iod, &ss);
        gf_bs_del(last);
        if (height ==
            GF_OK) { /*remember program number for service/program selection*/
          if (client->program->pmt_iod)
            client->program->pmt_iod->ServiceID =
                client->program
                    ->number; /*if empty IOD (freebox case), discard it and use
                                 dynamic declaration of object*/
          if (!gf_list_count(client->program->pmt_iod->ESDescriptors)) {
            gf_odf_desc_del((GF_Descriptor *)client->program->pmt_iod);
            client->program->pmt_iod = NULL;
          }
        }
      } else if (pos == GF_M2TS_METADATA_POINTER_DESCRIPTOR) {
        GF_BitStream *avail_in;
        GF_M2TS_MetadataPointerDescriptor *pat;
        avail_in = gf_bs_new((char *)substrs + 6, settings, GF_BITSTREAM_READ);
        pat = gf_m2ts_read_metadata_pointer_descriptor(avail_in, settings);
        gf_bs_del(avail_in);
        if (pat->application_format_identifier == GF_M2TS_META_ID3 &&
            pat->format_identifier == GF_M2TS_META_ID3 &&
            pat->carriage_flag ==
                METADATA_CARRIAGE_SAME_TS) { /*HLS ID3 Metadata */
          client->program->metadata_pointer_descriptor = pat;
        } else { /* don't know what to do with it for now, delete */
          gf_m2ts_metadata_pointer_descriptor_del(pat);
        }
      } else {
        GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Skipping descriptor (0x%x) and others not "
                "supported\n",
                pos));
      }
      separate += 2 + settings;
    }
  }
  if (indexes <= 4 + col)
    return;
  substrs += 4 + col;
  indexes -= 4 + col;
  p_manager = 0; /* count de number of program related PMT received */
  for (traits = 0; traits < gf_list_count(ic->programs); traits++) {
    GF_M2TS_Program *user_data =
        (GF_M2TS_Program *)gf_list_get(ic->programs, traits);
    if (user_data->pmt_pid == client->logging) {
      break;
    }
  }
  idx = offs = host_call = cid = zfree = uid = 0;
  while (p_manager < indexes) {
    GF_M2TS_PES *quantum = NULL;
    GF_M2TS_SECTION_ES *node = NULL;
    GF_M2TS_ES *aux = NULL;
    Bool gamma = 0;
    u32 logging, infile, insn;
    infile = substrs[0];
    logging = ((substrs[1] & 0x1f) << 8) | substrs[2];
    start = ((substrs[3] & 0xf) << 8) | substrs[4];
    GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("stream_type :%d \n", infile));
    switch (infile) { /* PES */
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
      gamma = 1;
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
      GF_SAFEALLOC(quantum, GF_M2TS_PES);
      if (!quantum) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", logging));
        return;
      }
      quantum->cc = -1;
      quantum->flags = GF_M2TS_ES_IS_PES;
      if (gamma)
        quantum->flags |= GF_M2TS_INHERIT_PCR;
      aux = (GF_M2TS_ES *)quantum;
      break;
    case GF_M2TS_PRIVATE_DATA:
      GF_SAFEALLOC(quantum, GF_M2TS_PES);
      if (!quantum) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", logging));
        return;
      }
      quantum->cc = -1;
      quantum->flags = GF_M2TS_ES_IS_PES;
      aux = (GF_M2TS_ES *)quantum;
      break; /* Sections */
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
      GF_SAFEALLOC(node, GF_M2TS_SECTION_ES);
      if (!node) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", logging));
        return;
      }
      aux = (GF_M2TS_ES *)node;
      aux->flags |= GF_M2TS_ES_IS_SECTION; /* carriage of ISO_IEC_14496 data in
                                              sections */
      if (infile == GF_M2TS_SYSTEMS_MPEG4_SECTIONS) { /*MPEG-4 sections need to
be fully checked: if one section is lost, this means we lost one SL packet in
the AU so we must wait for the complete section again*/
        node->sec = gf_m2ts_section_filter_new(gf_m2ts_process_mpeg4section,
                                               0); /*create OD container*/
        if (!client->program->additional_ods) {
          client->program->additional_ods = gf_list_new();
          ic->has_4on2 = 1;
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
      GF_SAFEALLOC(node, GF_M2TS_SECTION_ES);
      if (!node) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", logging));
        return;
      }
      aux = (GF_M2TS_ES *)node;
      aux->flags |= GF_M2TS_ES_IS_SECTION;
      aux->logging = logging;
      aux->service_id = client->program->number;
      if (infile == GF_M2TS_PRIVATE_SECTION) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("AIT sections on pid %d\n", logging));
      } else if (infile == GF_M2TS_QUALITY_SEC) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("Quality metadata sections on pid %d\n", logging));
      } else if (infile == GF_M2TS_MORE_SEC) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("MORE sections on pid %d\n", logging));
      } else {
        GF_LOG(
            GF_LOG_INFO, GF_LOG_CONTAINER,
            ("stream type DSM CC user private sections on pid %d \n", logging));
      } /* NULL means: trigger the call to on_event with DVB_GENERAL type and
           the raw section as payload */
      node->sec = gf_m2ts_section_filter_new(
          NULL,
          1); // ses->sec->service_id = pmt->program->number; break ; case
              // GF_M2TS_MPE_SECTIONS : if ( ! ic -> prefix_present ) { GF_LOG (
              // GF_LOG_INFO , GF_LOG_CONTAINER , ( "stream type MPE found : pid
              // = %d \n" , logging ) ) ; #ifdef GPAC_ENABLE_MPE aux =
              // gf_dvb_mpe_section_new ( ) ; if ( aux -> flags &
              // GF_M2TS_ES_IS_SECTION ) { /* NULL means: trigger the call to
              // on_event with DVB_GENERAL type and the raw section as payload
              // */ ( ( GF_M2TS_SECTION_ES * ) aux ) -> sec =
              // gf_m2ts_section_filter_new ( NULL , 1 ) ; } #endif break ; }
              // default : GF_LOG ( GF_LOG_WARNING , GF_LOG_CONTAINER , (
              // "[MPEG-2 TS] Stream type (0x%x) for PID %d not supported\n" ,
              // infile , logging ) ) ; //GF_LOG(/*GF_LOG_WARNING*/GF_LOG_ERROR,
              // GF_LOG_CONTAINER, ("[MPEG-2 TS] Stream type (0x%x) for PID %d
              // not supported\n", stream_type, pid ) ); break ; } if ( aux ) {
              // aux -> infile = ( infile == GF_M2TS_PRIVATE_DATA ) ? 0 : infile
              // ; aux -> program = client -> program ; aux -> logging = logging
              // ; aux -> component_tag = -1 ; } p_manager += 5 ; substrs += 5 ;
              // while ( start ) { u8 pos = substrs [ 0 ] ; u32 settings =
              // substrs [ 1 ] ; if ( aux ) { switch ( pos ) { case
              // GF_M2TS_ISO_639_LANGUAGE_DESCRIPTOR : if ( quantum ) quantum ->
              // lang = GF_4CC ( ' ' , substrs [ 2 ] , substrs [ 3 ] , substrs [
              // 4 ] ) ; break ; case GF_M2TS_MPEG4_SL_DESCRIPTOR : aux ->
              // mpeg4_es_id = ( ( u32 ) substrs [ 2 ] & 0x1f ) << 8 | substrs [
              // 3 ] ; aux -> flags |= GF_M2TS_ES_IS_SL ; break ; case
              // GF_M2TS_REGISTRATION_DESCRIPTOR : insn = GF_4CC ( substrs [ 2 ]
              // , substrs [ 3 ] , substrs [ 4 ] , substrs [ 5 ] ) ; /*cf
              // http://www.smpte-ra.org/mpegreg/mpegreg.html*/ switch ( insn )
              // { case GF_M2TS_RA_STREAM_AC3 : aux -> infile =
              // GF_M2TS_AUDIO_AC3 ; break ; case GF_M2TS_RA_STREAM_VC1 : aux ->
              // infile = GF_M2TS_VIDEO_VC1 ; break ; case
              // GF_M2TS_RA_STREAM_GPAC : if ( settings == 8 ) { aux -> infile =
              // GF_4CC ( substrs [ 6 ] , substrs [ 7 ] , substrs [ 8 ] ,
              // substrs [ 9 ] ) ; aux -> flags |= GF_M2TS_GPAC_CODEC_ID ; break
              // ; } default : GF_LOG ( GF_LOG_INFO , GF_LOG_CONTAINER , (
              // "Unknown registration descriptor %s\n" , gf_4cc_to_str ( insn )
              // ) ) ; break ; } break ; case GF_M2TS_DVB_EAC3_DESCRIPTOR : aux
              // -> infile = GF_M2TS_AUDIO_EC3 ; break ; case
              // GF_M2TS_DVB_DATA_BROADCAST_ID_DESCRIPTOR : { u32 tc = substrs [
              // 2 ] << 8 | substrs [ 3 ] ; if ( ( tc == 0xB ) && node && ! node
              // -> sec ) { node -> sec = gf_m2ts_section_filter_new ( NULL , 1
              // ) ; } } break ; case GF_M2TS_DVB_SUBTITLING_DESCRIPTOR : if (
              // quantum ) { quantum -> sub . length [ 0 ] = substrs [ 2 ] ;
              // quantum -> sub . length [ 1 ] = substrs [ 3 ] ; quantum -> sub
              // . length [ 2 ] = substrs [ 4 ] ; quantum -> sub . list =
              // substrs [ 5 ] ; quantum -> sub . rpy = ( substrs [ 6 ] << 8 ) |
              // substrs [ 7 ] ; quantum -> sub . size = ( substrs [ 8 ] << 8 )
              // | substrs [ 9 ] ; } aux -> infile = GF_M2TS_DVB_SUBTITLE ;
              // break ; case GF_M2TS_DVB_STREAM_IDENTIFIER_DESCRIPTOR : { aux
              // -> component_tag = substrs [ 2 ] ; GF_LOG ( GF_LOG_DEBUG ,
              // GF_LOG_CONTAINER , ( "Component Tag: %d on Program %d\n" , aux
              // -> component_tag , aux -> program -> number ) ) ; } break ;
              // case GF_M2TS_DVB_TELETEXT_DESCRIPTOR : aux -> infile =
              // GF_M2TS_DVB_TELETEXT ; break ; case
              // GF_M2TS_DVB_VBI_DATA_DESCRIPTOR : aux -> infile =
              // GF_M2TS_DVB_VBI ; break ; case GF_M2TS_HIERARCHY_DESCRIPTOR :
              // if ( quantum ) { u8 rec ; GF_BitStream * klinux_errno =
              // gf_bs_new ( ( const char * ) substrs , indexes ,
              // GF_BITSTREAM_READ ) ; /*u32 skip = */ gf_bs_read_int (
              // klinux_errno , 16 ) ; /*u8 res1 = */ gf_bs_read_int (
              // klinux_errno , 1 ) ; /*u8 temp_scal = */ gf_bs_read_int (
              // klinux_errno , 1 ) ; /*u8 spatial_scal = */ gf_bs_read_int (
              // klinux_errno , 1 ) ; /*u8 quality_scal = */ gf_bs_read_int (
              // klinux_errno , 1 ) ; /*u8 hierarchy_type = */ gf_bs_read_int (
              // klinux_errno , 4 ) ; /*u8 res2 = */ gf_bs_read_int (
              // klinux_errno , 2 ) ; /*u8 hierarchy_layer_index = */
              // gf_bs_read_int ( klinux_errno , 6 ) ; /*u8 tref_not_present =
              // */ gf_bs_read_int ( klinux_errno , 1 ) ; /*u8 res3 = */
              // gf_bs_read_int ( klinux_errno , 1 ) ; rec = gf_bs_read_int (
              // klinux_errno , 6 ) ; /*u8 res4 = */ gf_bs_read_int (
              // klinux_errno , 2 ) ; /*u8 hierarchy_channel = */ gf_bs_read_int
              // ( klinux_errno , 6 ) ; gf_bs_del ( klinux_errno ) ; quantum ->
              // depends_on_pid = 1 + rec ; } break ; case
              // GF_M2TS_METADATA_DESCRIPTOR : { GF_BitStream * verbose ;
              // GF_M2TS_MetadataDescriptor * number ; verbose = gf_bs_new ( (
              // char * ) substrs + 2 , settings , GF_BITSTREAM_READ ) ; number
              // = gf_m2ts_read_metadata_descriptor ( verbose , settings ) ;
              // gf_bs_del ( verbose ) ; if ( number ->
              // application_format_identifier == GF_M2TS_META_ID3 && number ->
              // format_identifier == GF_M2TS_META_ID3 ) { /*HLS ID3 Metadata */
              // if ( quantum ) { quantum -> metadata_descriptor = number ;
              // quantum -> infile = GF_M2TS_METADATA_ID3_HLS ; } } else { /*
              // don't know what to do with it for now, delete */
              // gf_m2ts_metadata_descriptor_del ( number ) ; } } break ;
              // default : GF_LOG ( GF_LOG_DEBUG , GF_LOG_CONTAINER , ( "[MPEG-2
              // TS] skipping descriptor (0x%x) not supported\n" , pos ) ) ;
              // break ; } } substrs += settings + 2 ; p_manager += settings + 2
              // ; if ( start < settings + 2 ) { GF_LOG ( GF_LOG_ERROR ,
              // GF_LOG_CONTAINER , ( "[MPEG-2 TS] Invalid PMT es descriptor
              // size for PID %d\n" , logging ) ) ; break ; } start -= settings
              // + 2 ; } if ( aux && ! aux -> infile ) { gf_free ( aux ) ; aux =
              // NULL ; GF_LOG ( GF_LOG_ERROR , GF_LOG_CONTAINER , ( "[MPEG-2
              // TS] Private Stream type (0x%x) for PID %d not supported\n" ,
              // infile , logging ) ) ; } if ( ! aux ) continue ; if ( ic -> ess
              // [ logging ] ) { //this is component reuse across programs,
              // overwrite the previously declared stream ... if ( file &
              // GF_M2TS_TABLE_FOUND ) { GF_LOG ( GF_LOG_INFO , GF_LOG_CONTAINER
              // , ( "[MPEG-2 TS] PID %d reused across programs %d and %d, not
              // completely supported\n" , logging , ic -> ess [ logging ] ->
              // program -> number , aux -> program -> number ) ) ; //add stream
              // to program but don't reassign the pid table until the stream is
              // playing (>GF_M2TS_PES_FRAMING_SKIP) gf_list_add ( client ->
              // program -> streams , aux ) ; if ( ! ( aux -> flags &
              // GF_M2TS_ES_IS_SECTION ) ) gf_m2ts_set_pes_framing ( quantum ,
              // GF_M2TS_PES_FRAMING_SKIP ) ; magick_restrict ++ ; //skip
              // assignment below aux = NULL ; } /*watchout for pmt update -
              // FIXME this likely won't work in most cases*/ else { GF_M2TS_ES
              // * hdr = ic -> ess [ aux -> logging ] ; if ( ( hdr -> infile ==
              // aux -> infile ) && ( ( hdr -> flags &
              // GF_M2TS_ES_STATIC_FLAGS_MASK ) == ( aux -> flags &
              // GF_M2TS_ES_STATIC_FLAGS_MASK ) ) && ( hdr -> mpeg4_es_id == aux
              // -> mpeg4_es_id ) && ( ( hdr -> flags & GF_M2TS_ES_IS_SECTION )
              // || ( ( GF_M2TS_PES * ) hdr ) -> lang == ( ( GF_M2TS_PES * ) aux
              // ) -> lang ) ) { gf_free ( aux ) ; aux = NULL ; } else {
              // gf_m2ts_es_del ( hdr , ic ) ; ic -> ess [ aux -> logging ] =
              // NULL ; } } } if ( aux ) { ic -> ess [ aux -> logging ] = aux ;
              // gf_list_add ( client -> program -> streams , aux ) ; if ( ! (
              // aux -> flags & GF_M2TS_ES_IS_SECTION ) )
              // gf_m2ts_set_pes_framing ( quantum , GF_M2TS_PES_FRAMING_SKIP )
              // ; magick_restrict ++ ; } if ( aux -> infile ==
              // GF_M2TS_VIDEO_HEVC ) idx ++ ; else if ( aux -> infile ==
              // GF_M2TS_VIDEO_HEVC_TEMPORAL ) offs ++ ; else if ( aux -> infile
              // == GF_M2TS_VIDEO_SHVC ) host_call ++ ; else if ( aux -> infile
              // == GF_M2TS_VIDEO_SHVC_TEMPORAL ) cid ++ ; else if ( aux ->
              // infile == GF_M2TS_VIDEO_MHVC ) zfree ++ ; else if ( aux ->
              // infile == GF_M2TS_VIDEO_MHVC_TEMPORAL ) uid ++ ; } //Table
              // 2-139, implied hierarchy indexes if ( offs + host_call + cid +
              // zfree + uid ) { for ( traits = 0 ; traits < gf_list_count (
              // client -> program -> streams ) ; traits ++ ) { GF_M2TS_PES *
              // aux = ( GF_M2TS_PES * ) gf_list_get ( client -> program ->
              // streams , traits ) ; if ( ! ( aux -> flags & GF_M2TS_ES_IS_PES
              // ) ) continue ; if ( aux -> depends_on_pid ) continue ; switch (
              // aux -> infile ) { case GF_M2TS_VIDEO_HEVC_TEMPORAL : aux ->
              // depends_on_pid = 1 ; break ; case GF_M2TS_VIDEO_SHVC : if ( !
              // offs ) aux -> depends_on_pid = 1 ; else aux -> depends_on_pid =
              // 2 ; break ; case GF_M2TS_VIDEO_SHVC_TEMPORAL : aux ->
              // depends_on_pid = 3 ; break ; case GF_M2TS_VIDEO_MHVC : if ( !
              // offs ) aux -> depends_on_pid = 1 ; else aux -> depends_on_pid =
              // 2 ; break ; case GF_M2TS_VIDEO_MHVC_TEMPORAL : if ( ! offs )
              // aux -> depends_on_pid = 2 ; else aux -> depends_on_pid = 3 ;
              // break ; } } } if ( magick_restrict ) { u32 traits ; //translate
              // hierarchy descriptors indexes into PIDs - check whether the
              // PMT-index rules are the same for HEVC for ( traits = 0 ; traits
              // < gf_list_count ( client -> program -> streams ) ; traits ++ )
              // { GF_M2TS_PES * buffer = NULL ; GF_M2TS_PES * aux = (
              // GF_M2TS_PES * ) gf_list_get ( client -> program -> streams ,
              // traits ) ; if ( ! ( aux -> flags & GF_M2TS_ES_IS_PES ) )
              // continue ; if ( ! aux -> depends_on_pid ) continue ; //fixeme
              // we are not always assured that hierarchy_layer_index matches
              // the stream index... //+1 is because our first stream is the PMT
              // buffer = ( GF_M2TS_PES * ) gf_list_get ( client -> program ->
              // streams , aux -> depends_on_pid ) ; if ( buffer ) { aux ->
              // depends_on_pid = buffer -> logging ; } else { GF_LOG (
              // GF_LOG_WARNING , GF_LOG_CONTAINER , ( "[M2TS] Wrong dependency
              // index in hierarchy descriptor, assuming non-scalable stream\n"
              // ) ) ; aux -> depends_on_pid = 0 ; } } image_view = ( file &
              // GF_M2TS_TABLE_FOUND ) ? GF_M2TS_EVT_PMT_FOUND :
              // GF_M2TS_EVT_PMT_UPDATE ; if ( ic -> on_event ) ic -> on_event (
              // ic , image_view , client -> program ) ; } else { /* if we found
              // no new ES it's simply a repeat of the PMT */ if ( ic ->
              // on_event ) ic -> on_event ( ic , GF_M2TS_EVT_PMT_REPEAT ,
              // client -> program ) ; } }