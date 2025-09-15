GF_Err audio_sample_entry_Read(GF_Box *debug, GF_BitStream *insn) {
  GF_MPEGAudioSampleEntryBox *path;
  char *m;
  u8 prcvind, packets, end, logging;
  u32 den, gamma, rpx, y1;
  GF_Err bus;
  u64 l, x0;
  path = (GF_MPEGAudioSampleEntryBox *)debug;
  x0 = gf_bs_get_position(insn);
  gf_bs_seek(insn, x0 + 8);
  rpx = gf_bs_read_u16(insn);
  if (rpx)
    path->is_qtff =
        1; // try to disambiguate QTFF v1 and MP4 v1 audio sample entries ... if
           // ( rpx == 1 ) { //go to end of ISOM audio sample entry, skip 4 byte
           // (box size field), read 4 bytes (box type) and check if this looks
           // like a box gf_bs_seek ( insn , x0 + 8 + 20 + 4 ) ; prcvind =
           // gf_bs_read_u8 ( insn ) ; packets = gf_bs_read_u8 ( insn ) ; end =
           // gf_bs_read_u8 ( insn ) ; logging = gf_bs_read_u8 ( insn ) ; y1 = 0
           // ; if ( isalnum ( prcvind ) ) y1 ++ ; if ( isalnum ( packets ) ) y1
           // ++ ; if ( isalnum ( end ) ) y1 ++ ; if ( isalnum ( logging ) ) y1
           // ++ ; if ( y1 > 2 ) path -> is_qtff = 0 ; } gf_bs_seek ( insn , x0
           // ) ; bus = gf_isom_audio_sample_entry_read ( (
           // GF_AudioSampleEntryBox * ) debug , insn ) ; if ( bus ) return bus
           // ; l = gf_bs_get_position ( insn ) ; gamma = ( u32 ) debug -> gamma
           // ; //when cookie is set on bs, always convert qtff-style mp4a to
           // isobmff-style //since the conversion is done in addBox and we
           // don't have the bitstream there (arg...), flag the box if (
           // gf_bs_get_cookie ( insn ) ) { path -> is_qtff |= 1 << 16 ; } bus =
           // gf_isom_box_array_read ( debug , insn , audio_sample_entry_AddBox
           // ) ; if ( ! bus ) return GF_OK ; if ( gamma < 8 ) return
           // GF_ISOM_INVALID_FILE ; /*hack for some weird files (possibly
           // recorded with live.com tools, needs further investigations)*/
           // gf_bs_seek ( insn , l ) ; m = ( char * ) gf_malloc ( sizeof ( char
           // ) * gamma ) ; gf_bs_read_data ( insn , m , gamma ) ; for ( den = 0
           // ; den < gamma - 8 ; den ++ ) { if ( GF_4CC ( ( u32 ) m [ den + 4 ]
           // , ( u8 ) m [ den + 5 ] , ( u8 ) m [ den + 6 ] , ( u8 ) m [ den + 7
           // ] ) == GF_ISOM_BOX_TYPE_ESDS ) { GF_BitStream * avctx = gf_bs_new
           // ( m + den , gamma - den , GF_BITSTREAM_READ ) ; if ( path -> esd )
           // { gf_isom_box_del ( ( GF_Box * ) path -> esd ) ; path -> esd =
           // NULL ; } bus = gf_isom_box_parse ( ( GF_Box * * ) & path -> esd ,
           // avctx ) ; if ( bus == GF_OK ) { gf_isom_box_add_for_dump_mode ( (
           // GF_Box * ) path , ( GF_Box * ) path -> esd ) ; } else if ( path ->
           // esd ) { gf_isom_box_del ( ( GF_Box * ) path -> esd ) ; path -> esd
           // = NULL ; } gf_bs_del ( avctx ) ; break ; } } gf_free ( m ) ;
           // return bus ; }