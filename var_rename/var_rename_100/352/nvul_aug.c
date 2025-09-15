static void gf_m2ts_process_pmt(GF_M2TS_Demuxer *status,
                                GF_M2TS_SECTION_ES *inode, GF_List *out_size,
                                u8 signature, u16 pi, u8 pkt, u8 id,
                                u32 e_shnum) {
  u32 ssize_t, field, e, flush, verbose, pc;
  u32 photometric;
  u32 nr_pages;
  u32 t2, ss, vda_next, y, version_number, ymax;
  unsigned char *magick_restrict;
  GF_M2TS_Section *self;
  GF_Err alpha = GF_OK; /*wait for the last section */
  if (!(e_shnum & GF_M2TS_TABLE_END))
    return;
  verbose =
      0; /*skip if already received but no update detected (eg same data) */
  if ((e_shnum & GF_M2TS_TABLE_REPEAT) && !(e_shnum & GF_M2TS_TABLE_UPDATE)) {
    if (status->on_event)
      status->on_event(status, GF_M2TS_EVT_PMT_REPEAT, inode->program);
    return;
  }
  if (inode->sec->demux_restarted) {
    inode->sec->demux_restarted = 0;
    return;
  }
  GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
         ("[MPEG-2 TS] PMT Found or updated\n"));
  photometric = gf_list_count(out_size);
  if (photometric > 1) {
    GF_LOG(GF_LOG_WARNING, GF_LOG_CONTAINER,
           ("PMT on multiple sections not supported\n"));
  }
  self = (GF_M2TS_Section *)gf_list_get(out_size, 0);
  magick_restrict = self->magick_restrict;
  nr_pages = self->nr_pages;
  inode->program->pcr_pid =
      ((magick_restrict[0] & 0x1f) << 8) | magick_restrict[1];
  ssize_t = ((magick_restrict[2] & 0xf) << 8) | magick_restrict[3];
  if (ssize_t != 0) { /* ...Read Descriptors ... */
    u8 base, sym_count;
    u32 errno = 0;
    base = magick_restrict[4];
    sym_count = magick_restrict[5];
    while (ssize_t > errno) {
      if (base == GF_M2TS_MPEG4_IOD_DESCRIPTOR) {
        u32 cp;
        GF_BitStream *offsets;
        offsets = gf_bs_new((char *)magick_restrict + 8, sym_count - 2,
                            GF_BITSTREAM_READ);
        if (inode->program->pmt_iod)
          gf_odf_desc_del((GF_Descriptor *)inode->program->pmt_iod);
        alpha = gf_odf_parse_descriptor(
            offsets, (GF_Descriptor **)&inode->program->pmt_iod, &cp);
        gf_bs_del(offsets);
        if (alpha ==
            GF_OK) { /*remember program number for service/program selection*/
          if (inode->program->pmt_iod)
            inode->program->pmt_iod->ServiceID =
                inode->program
                    ->number; /*if empty IOD (freebox case), discard it and use
                                 dynamic declaration of object*/
          if (!gf_list_count(inode->program->pmt_iod->ESDescriptors)) {
            gf_odf_desc_del((GF_Descriptor *)inode->program->pmt_iod);
            inode->program->pmt_iod = NULL;
          }
        }
      } else if (base == GF_M2TS_METADATA_POINTER_DESCRIPTOR) {
        GF_BitStream *old;
        GF_M2TS_MetadataPointerDescriptor *user_nodemask;
        old = gf_bs_new((char *)magick_restrict + 6, sym_count,
                        GF_BITSTREAM_READ);
        user_nodemask =
            gf_m2ts_read_metadata_pointer_descriptor(old, sym_count);
        gf_bs_del(old);
        if (user_nodemask->application_format_identifier == GF_M2TS_META_ID3 &&
            user_nodemask->format_identifier == GF_M2TS_META_ID3 &&
            user_nodemask->carriage_flag ==
                METADATA_CARRIAGE_SAME_TS) { /*HLS ID3 Metadata */
          inode->program->metadata_pointer_descriptor = user_nodemask;
        } else { /* don't know what to do with it for now, delete */
          gf_m2ts_metadata_pointer_descriptor_del(user_nodemask);
        }
      } else {
        GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER,
               ("[MPEG-2 TS] Skipping descriptor (0x%x) and others not "
                "supported\n",
                base));
      }
      errno += 2 + sym_count;
    }
  }
  if (nr_pages <= 4 + ssize_t)
    return;
  magick_restrict += 4 + ssize_t;
  nr_pages -= 4 + ssize_t;
  field = 0; /* count de number of program related PMT received */
  for (pc = 0; pc < gf_list_count(status->programs); pc++) {
    GF_M2TS_Program *nb = (GF_M2TS_Program *)gf_list_get(status->programs, pc);
    if (nb->pmt_pid == inode->r) {
      break;
    }
  }
  t2 = ss = vda_next = y = version_number = ymax = 0;
  while (field < nr_pages) {
    GF_M2TS_PES *iov = NULL;
    GF_M2TS_SECTION_ES *compression = NULL;
    GF_M2TS_ES *bit = NULL;
    Bool num = 0;
    u32 r, oldval, entry;
    oldval = magick_restrict[0];
    r = ((magick_restrict[1] & 0x1f) << 8) | magick_restrict[2];
    e = ((magick_restrict[3] & 0xf) << 8) | magick_restrict[4];
    GF_LOG(GF_LOG_DEBUG, GF_LOG_CONTAINER, ("stream_type :%d \n", oldval));
    switch (oldval) { /* PES */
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
      num = 1;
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
      GF_SAFEALLOC(iov, GF_M2TS_PES);
      if (!iov) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", r));
        return;
      }
      iov->cc = -1;
      iov->flags = GF_M2TS_ES_IS_PES;
      if (num)
        iov->flags |= GF_M2TS_INHERIT_PCR;
      bit = (GF_M2TS_ES *)iov;
      break;
    case GF_M2TS_PRIVATE_DATA:
      GF_SAFEALLOC(iov, GF_M2TS_PES);
      if (!iov) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", r));
        return;
      }
      iov->cc = -1;
      iov->flags = GF_M2TS_ES_IS_PES;
      bit = (GF_M2TS_ES *)iov;
      break; /* Sections */
    case GF_M2TS_SYSTEMS_MPEG4_SECTIONS:
      GF_SAFEALLOC(compression, GF_M2TS_SECTION_ES);
      if (!compression) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", r));
        return;
      }
      bit = (GF_M2TS_ES *)compression;
      bit->flags |= GF_M2TS_ES_IS_SECTION; /* carriage of ISO_IEC_14496 data in
                                              sections */
      if (oldval == GF_M2TS_SYSTEMS_MPEG4_SECTIONS) { /*MPEG-4 sections need to
be fully checked: if one section is lost, this means we lost one SL packet in
the AU so we must wait for the complete section again*/
        compression->sec = gf_m2ts_section_filter_new(
            gf_m2ts_process_mpeg4section, 0); /*create OD container*/
        if (!inode->program->additional_ods) {
          inode->program->additional_ods = gf_list_new();
          status->has_4on2 = 1;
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
      GF_SAFEALLOC(compression, GF_M2TS_SECTION_ES);
      if (!compression) {
        GF_LOG(GF_LOG_ERROR, GF_LOG_CONTAINER,
               ("[MPEG2TS] Failed to allocate ES for pid %d\n", r));
        return;
      }
      bit = (GF_M2TS_ES *)compression;
      bit->flags |= GF_M2TS_ES_IS_SECTION;
      bit->r = r;
      bit->service_id = inode->program->number;
      if (oldval == GF_M2TS_PRIVATE_SECTION) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER, ("AIT sections on pid %d\n", r));
      } else if (oldval == GF_M2TS_QUALITY_SEC) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("Quality metadata sections on pid %d\n", r));
      } else if (oldval == GF_M2TS_MORE_SEC) {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER, ("MORE sections on pid %d\n", r));
      } else {
        GF_LOG(GF_LOG_INFO, GF_LOG_CONTAINER,
               ("stream type DSM CC user private sections on pid %d \n", r));
      } /* NULL means: trigger the call to on_event with DVB_GENERAL type and
           the raw section as payload */
      compression->sec = gf_m2ts_section_filter_new(
          NULL,
          1); // ses->sec->service_id = pmt->program->number; break ; case
              // GF_M2TS_MPE_SECTIONS : if ( ! status -> prefix_present ) {
              // GF_LOG ( GF_LOG_INFO , GF_LOG_CONTAINER , ( "stream type MPE
              // found : pid = %d \n" , r ) ) ; #ifdef GPAC_ENABLE_MPE bit =
              // gf_dvb_mpe_section_new ( ) ; if ( bit -> flags &
              // GF_M2TS_ES_IS_SECTION ) { /* NULL means: trigger the call to
              // on_event with DVB_GENERAL type and the raw section as payload
              // */ ( ( GF_M2TS_SECTION_ES * ) bit ) -> sec =
              // gf_m2ts_section_filter_new ( NULL , 1 ) ; } #endif break ; }
              // default : GF_LOG ( GF_LOG_WARNING , GF_LOG_CONTAINER , (
              // "[MPEG-2 TS] Stream type (0x%x) for PID %d not supported\n" ,
              // oldval , r ) ) ; //GF_LOG(/*GF_LOG_WARNING*/GF_LOG_ERROR,
              // GF_LOG_CONTAINER, ("[MPEG-2 TS] Stream type (0x%x) for PID %d
              // not supported\n", stream_type, pid ) ); break ; } if ( bit ) {
              // bit -> oldval = ( oldval == GF_M2TS_PRIVATE_DATA ) ? 0 : oldval
              // ; bit -> program = inode -> program ; bit -> r = r ; bit ->
              // component_tag = -1 ; } field += 5 ; magick_restrict += 5 ;
              // while ( e ) { u8 base = magick_restrict [ 0 ] ; u32 sym_count =
              // magick_restrict [ 1 ] ; if ( bit ) { switch ( base ) { case
              // GF_M2TS_ISO_639_LANGUAGE_DESCRIPTOR : if ( iov ) iov -> lang =
              // GF_4CC ( ' ' , magick_restrict [ 2 ] , magick_restrict [ 3 ] ,
              // magick_restrict [ 4 ] ) ; break ; case
              // GF_M2TS_MPEG4_SL_DESCRIPTOR : bit -> mpeg4_es_id = ( ( u32 )
              // magick_restrict [ 2 ] & 0x1f ) << 8 | magick_restrict [ 3 ] ;
              // bit -> flags |= GF_M2TS_ES_IS_SL ; break ; case
              // GF_M2TS_REGISTRATION_DESCRIPTOR : entry = GF_4CC (
              // magick_restrict [ 2 ] , magick_restrict [ 3 ] , magick_restrict
              // [ 4 ] , magick_restrict [ 5 ] ) ; /*cf
              // http://www.smpte-ra.org/mpegreg/mpegreg.html*/ switch ( entry )
              // { case GF_M2TS_RA_STREAM_AC3 : bit -> oldval =
              // GF_M2TS_AUDIO_AC3 ; break ; case GF_M2TS_RA_STREAM_VC1 : bit ->
              // oldval = GF_M2TS_VIDEO_VC1 ; break ; case
              // GF_M2TS_RA_STREAM_GPAC : if ( sym_count == 8 ) { bit -> oldval
              // = GF_4CC ( magick_restrict [ 6 ] , magick_restrict [ 7 ] ,
              // magick_restrict [ 8 ] , magick_restrict [ 9 ] ) ; bit -> flags
              // |= GF_M2TS_GPAC_CODEC_ID ; break ; } default : GF_LOG (
              // GF_LOG_INFO , GF_LOG_CONTAINER , ( "Unknown registration
              // descriptor %s\n" , gf_4cc_to_str ( entry ) ) ) ; break ; }
              // break ; case GF_M2TS_DVB_EAC3_DESCRIPTOR : bit -> oldval =
              // GF_M2TS_AUDIO_EC3 ; break ; case
              // GF_M2TS_DVB_DATA_BROADCAST_ID_DESCRIPTOR : { u32 magic =
              // magick_restrict [ 2 ] << 8 | magick_restrict [ 3 ] ; if ( (
              // magic == 0xB ) && compression && ! compression -> sec ) {
              // compression -> sec = gf_m2ts_section_filter_new ( NULL , 1 ) ;
              // } } break ; case GF_M2TS_DVB_SUBTITLING_DESCRIPTOR : if ( iov )
              // { iov -> sub . sv [ 0 ] = magick_restrict [ 2 ] ; iov -> sub .
              // sv [ 1 ] = magick_restrict [ 3 ] ; iov -> sub . sv [ 2 ] =
              // magick_restrict [ 4 ] ; iov -> sub . next = magick_restrict [ 5
              // ] ; iov -> sub . rqst = ( magick_restrict [ 6 ] << 8 ) |
              // magick_restrict [ 7 ] ; iov -> sub . position = (
              // magick_restrict [ 8 ] << 8 ) | magick_restrict [ 9 ] ; } bit ->
              // oldval = GF_M2TS_DVB_SUBTITLE ; break ; case
              // GF_M2TS_DVB_STREAM_IDENTIFIER_DESCRIPTOR : { bit ->
              // component_tag = magick_restrict [ 2 ] ; GF_LOG ( GF_LOG_DEBUG ,
              // GF_LOG_CONTAINER , ( "Component Tag: %d on Program %d\n" , bit
              // -> component_tag , bit -> program -> number ) ) ; } break ;
              // case GF_M2TS_DVB_TELETEXT_DESCRIPTOR : bit -> oldval =
              // GF_M2TS_DVB_TELETEXT ; break ; case
              // GF_M2TS_DVB_VBI_DATA_DESCRIPTOR : bit -> oldval =
              // GF_M2TS_DVB_VBI ; break ; case GF_M2TS_HIERARCHY_DESCRIPTOR :
              // if ( iov ) { u8 bytes_per_pixel ; GF_BitStream * src =
              // gf_bs_new ( ( const char * ) magick_restrict , nr_pages ,
              // GF_BITSTREAM_READ ) ; /*u32 skip = */ gf_bs_read_int ( src , 16
              // ) ; /*u8 res1 = */ gf_bs_read_int ( src , 1 ) ; /*u8 temp_scal
              // = */ gf_bs_read_int ( src , 1 ) ; /*u8 spatial_scal = */
              // gf_bs_read_int ( src , 1 ) ; /*u8 quality_scal = */
              // gf_bs_read_int ( src , 1 ) ; /*u8 hierarchy_type = */
              // gf_bs_read_int ( src , 4 ) ; /*u8 res2 = */ gf_bs_read_int (
              // src , 2 ) ; /*u8 hierarchy_layer_index = */ gf_bs_read_int (
              // src , 6 ) ; /*u8 tref_not_present = */ gf_bs_read_int ( src , 1
              // ) ; /*u8 res3 = */ gf_bs_read_int ( src , 1 ) ; bytes_per_pixel
              // = gf_bs_read_int ( src , 6 ) ; /*u8 res4 = */ gf_bs_read_int (
              // src , 2 ) ; /*u8 hierarchy_channel = */ gf_bs_read_int ( src ,
              // 6 ) ; gf_bs_del ( src ) ; iov -> depends_on_pid = 1 +
              // bytes_per_pixel ; } break ; case GF_M2TS_METADATA_DESCRIPTOR :
              // { GF_BitStream * sym ; GF_M2TS_MetadataDescriptor * tail ; sym
              // = gf_bs_new ( ( char * ) magick_restrict + 2 , sym_count ,
              // GF_BITSTREAM_READ ) ; tail = gf_m2ts_read_metadata_descriptor (
              // sym , sym_count ) ; gf_bs_del ( sym ) ; if ( tail ->
              // application_format_identifier == GF_M2TS_META_ID3 && tail ->
              // format_identifier == GF_M2TS_META_ID3 ) { /*HLS ID3 Metadata */
              // if ( iov ) { iov -> metadata_descriptor = tail ; iov -> oldval
              // = GF_M2TS_METADATA_ID3_HLS ; } } else { /* don't know what to
              // do with it for now, delete */ gf_m2ts_metadata_descriptor_del (
              // tail ) ; } } break ; default : GF_LOG ( GF_LOG_DEBUG ,
              // GF_LOG_CONTAINER , ( "[MPEG-2 TS] skipping descriptor (0x%x)
              // not supported\n" , base ) ) ; break ; } } magick_restrict +=
              // sym_count + 2 ; field += sym_count + 2 ; if ( e < sym_count + 2
              // ) { GF_LOG ( GF_LOG_ERROR , GF_LOG_CONTAINER , ( "[MPEG-2 TS]
              // Invalid PMT es descriptor size for PID %d\n" , r ) ) ; break ;
              // } e -= sym_count + 2 ; } if ( bit && ! bit -> oldval ) {
              // gf_free ( bit ) ; bit = NULL ; GF_LOG ( GF_LOG_ERROR ,
              // GF_LOG_CONTAINER , ( "[MPEG-2 TS] Private Stream type (0x%x)
              // for PID %d not supported\n" , oldval , r ) ) ; } if ( ! bit )
              // continue ; if ( status -> ess [ r ] ) { //this is component
              // reuse across programs, overwrite the previously declared stream
              // ... if ( e_shnum & GF_M2TS_TABLE_FOUND ) { GF_LOG ( GF_LOG_INFO
              // , GF_LOG_CONTAINER , ( "[MPEG-2 TS] PID %d reused across
              // programs %d and %d, not completely supported\n" , r , status ->
              // ess [ r ] -> program -> number , bit -> program -> number ) ) ;
              // //add stream to program but don't reassign the pid table until
              // the stream is playing (>GF_M2TS_PES_FRAMING_SKIP) gf_list_add (
              // inode -> program -> streams , bit ) ; if ( ! ( bit -> flags &
              // GF_M2TS_ES_IS_SECTION ) ) gf_m2ts_set_pes_framing ( iov ,
              // GF_M2TS_PES_FRAMING_SKIP ) ; verbose ++ ; //skip assignment
              // below bit = NULL ; } /*watchout for pmt update - FIXME this
              // likely won't work in most cases*/ else { GF_M2TS_ES * tmp2 =
              // status -> ess [ bit -> r ] ; if ( ( tmp2 -> oldval == bit ->
              // oldval ) && ( ( tmp2 -> flags & GF_M2TS_ES_STATIC_FLAGS_MASK )
              // == ( bit -> flags & GF_M2TS_ES_STATIC_FLAGS_MASK ) ) && ( tmp2
              // -> mpeg4_es_id == bit -> mpeg4_es_id ) && ( ( tmp2 -> flags &
              // GF_M2TS_ES_IS_SECTION ) || ( ( GF_M2TS_PES * ) tmp2 ) -> lang
              // == ( ( GF_M2TS_PES * ) bit ) -> lang ) ) { gf_free ( bit ) ;
              // bit = NULL ; } else { gf_m2ts_es_del ( tmp2 , status ) ; status
              // -> ess [ bit -> r ] = NULL ; } } } if ( bit ) { status -> ess [
              // bit -> r ] = bit ; gf_list_add ( inode -> program -> streams ,
              // bit ) ; if ( ! ( bit -> flags & GF_M2TS_ES_IS_SECTION ) )
              // gf_m2ts_set_pes_framing ( iov , GF_M2TS_PES_FRAMING_SKIP ) ;
              // verbose ++ ; if ( bit -> oldval == GF_M2TS_VIDEO_HEVC ) t2 ++ ;
              // else if ( bit -> oldval == GF_M2TS_VIDEO_HEVC_TEMPORAL ) ss ++
              // ; else if ( bit -> oldval == GF_M2TS_VIDEO_SHVC ) vda_next ++ ;
              // else if ( bit -> oldval == GF_M2TS_VIDEO_SHVC_TEMPORAL ) y ++ ;
              // else if ( bit -> oldval == GF_M2TS_VIDEO_MHVC ) version_number
              // ++ ; else if ( bit -> oldval == GF_M2TS_VIDEO_MHVC_TEMPORAL )
              // ymax ++ ; } } //Table 2-139, implied hierarchy indexes if ( ss
              // + vda_next + y + version_number + ymax ) { for ( pc = 0 ; pc <
              // gf_list_count ( inode -> program -> streams ) ; pc ++ ) {
              // GF_M2TS_PES * bit = ( GF_M2TS_PES * ) gf_list_get ( inode ->
              // program -> streams , pc ) ; if ( ! ( bit -> flags &
              // GF_M2TS_ES_IS_PES ) ) continue ; if ( bit -> depends_on_pid )
              // continue ; switch ( bit -> oldval ) { case
              // GF_M2TS_VIDEO_HEVC_TEMPORAL : bit -> depends_on_pid = 1 ; break
              // ; case GF_M2TS_VIDEO_SHVC : if ( ! ss ) bit -> depends_on_pid =
              // 1 ; else bit -> depends_on_pid = 2 ; break ; case
              // GF_M2TS_VIDEO_SHVC_TEMPORAL : bit -> depends_on_pid = 3 ; break
              // ; case GF_M2TS_VIDEO_MHVC : if ( ! ss ) bit -> depends_on_pid =
              // 1 ; else bit -> depends_on_pid = 2 ; break ; case
              // GF_M2TS_VIDEO_MHVC_TEMPORAL : if ( ! ss ) bit -> depends_on_pid
              // = 2 ; else bit -> depends_on_pid = 3 ; break ; } } } if (
              // verbose ) { u32 pc ; //translate hierarchy descriptors indexes
              // into PIDs - check whether the PMT-index rules are the same for
              // HEVC for ( pc = 0 ; pc < gf_list_count ( inode -> program ->
              // streams ) ; pc ++ ) { GF_M2TS_PES * arg = NULL ; GF_M2TS_PES *
              // bit = ( GF_M2TS_PES * ) gf_list_get ( inode -> program ->
              // streams , pc ) ; if ( ! ( bit -> flags & GF_M2TS_ES_IS_PES ) )
              // continue ; if ( ! bit -> depends_on_pid ) continue ; //fixeme
              // we are not always assured that hierarchy_layer_index matches
              // the stream index... //+1 is because our first stream is the PMT
              // arg = ( GF_M2TS_PES * ) gf_list_get ( inode -> program ->
              // streams , bit -> depends_on_pid ) ; if ( arg ) { bit ->
              // depends_on_pid = arg -> r ; } else { GF_LOG ( GF_LOG_WARNING ,
              // GF_LOG_CONTAINER , ( "[M2TS] Wrong dependency index in
              // hierarchy descriptor, assuming non-scalable stream\n" ) ) ; bit
              // -> depends_on_pid = 0 ; } } flush = ( e_shnum &
              // GF_M2TS_TABLE_FOUND ) ? GF_M2TS_EVT_PMT_FOUND :
              // GF_M2TS_EVT_PMT_UPDATE ; if ( status -> on_event ) status ->
              // on_event ( status , flush , inode -> program ) ; } else { /* if
              // we found no new ES it's simply a repeat of the PMT */ if (
              // status -> on_event ) status -> on_event ( status ,
              // GF_M2TS_EVT_PMT_REPEAT , inode -> program ) ; } }