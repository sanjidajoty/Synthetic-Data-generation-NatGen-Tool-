GF_Err audio_sample_entry_Read(GF_Box *s, GF_BitStream *bs) {
  GF_MPEGAudioSampleEntryBox *in;
  char *section;
  u8 a, tlen, height, d;
  u32 i, size, magick_restrict, green_primary;
  GF_Err e;
  u64 pos, number_colors;
  in = (GF_MPEGAudioSampleEntryBox *)s;
  number_colors = gf_bs_get_position(bs);
  gf_bs_seek(bs, number_colors + 8);
  magick_restrict = gf_bs_read_u16(bs);
  if (magick_restrict)
    in->is_qtff =
        1; // try to disambiguate QTFF v1 and MP4 v1 audio sample entries ... if
           // ( magick_restrict == 1 ) { //go to end of ISOM audio sample entry,
           // skip 4 byte (box size field), read 4 bytes (box type) and check if
           // this looks like a box gf_bs_seek ( bs , number_colors + 8 + 20 + 4
           // ) ; a = gf_bs_read_u8 ( bs ) ; tlen = gf_bs_read_u8 ( bs ) ;
           // height = gf_bs_read_u8 ( bs ) ; d = gf_bs_read_u8 ( bs ) ;
           // green_primary = 0 ; if ( isalnum ( a ) ) green_primary ++ ; if (
           // isalnum ( tlen ) ) green_primary ++ ; if ( isalnum ( height ) )
           // green_primary ++ ; if ( isalnum ( d ) ) green_primary ++ ; if (
           // green_primary > 2 ) in -> is_qtff = 0 ; } gf_bs_seek ( bs ,
           // number_colors ) ; e = gf_isom_audio_sample_entry_read ( (
           // GF_AudioSampleEntryBox * ) s , bs ) ; if ( e ) return e ; pos =
           // gf_bs_get_position ( bs ) ; size = ( u32 ) s -> size ; //when
           // cookie is set on bs, always convert qtff-style mp4a to
           // isobmff-style //since the conversion is done in addBox and we
           // don't have the bitstream there (arg...), flag the box if (
           // gf_bs_get_cookie ( bs ) ) { in -> is_qtff |= 1 << 16 ; } e =
           // gf_isom_box_array_read ( s , bs , audio_sample_entry_AddBox ) ; if
           // ( ! e ) return GF_OK ; if ( size < 8 ) return GF_ISOM_INVALID_FILE
           // ; /*hack for some weird files (possibly recorded with live.com
           // tools, needs further investigations)*/ gf_bs_seek ( bs , pos ) ;
           // section = ( char * ) gf_malloc ( sizeof ( char ) * size ) ;
           // gf_bs_read_data ( bs , section , size ) ; for ( i = 0 ; i < size -
           // 8 ; i ++ ) { if ( GF_4CC ( ( u32 ) section [ i + 4 ] , ( u8 )
           // section [ i + 5 ] , ( u8 ) section [ i + 6 ] , ( u8 ) section [ i
           // + 7 ] ) == GF_ISOM_BOX_TYPE_ESDS ) { GF_BitStream * c = gf_bs_new
           // ( section + i , size - i , GF_BITSTREAM_READ ) ; if ( in -> esd )
           // { gf_isom_box_del ( ( GF_Box * ) in -> esd ) ; in -> esd = NULL ;
           // } e = gf_isom_box_parse ( ( GF_Box * * ) & in -> esd , c ) ; if (
           // e == GF_OK ) { gf_isom_box_add_for_dump_mode ( ( GF_Box * ) in , (
           // GF_Box * ) in -> esd ) ; } else if ( in -> esd ) { gf_isom_box_del
           // ( ( GF_Box * ) in -> esd ) ; in -> esd = NULL ; } gf_bs_del ( c )
           // ; break ; } } gf_free ( section ) ; return e ; }