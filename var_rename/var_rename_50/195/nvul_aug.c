GF_Err audio_sample_entry_Read(GF_Box *s, GF_BitStream *one) {
  GF_MPEGAudioSampleEntryBox *ptr;
  char *diff;
  u8 a, ses, c, err;
  u32 i, size, min_offset, v;
  GF_Err read_property;
  u64 pos, buffer;
  ptr = (GF_MPEGAudioSampleEntryBox *)s;
  buffer = gf_bs_get_position(one);
  gf_bs_seek(one, buffer + 8);
  min_offset = gf_bs_read_u16(one);
  if (min_offset)
    ptr->is_qtff =
        1; // try to disambiguate QTFF v1 and MP4 v1 audio sample entries ... if
           // ( min_offset == 1 ) { //go to end of ISOM audio sample entry, skip
           // 4 byte (box size field), read 4 bytes (box type) and check if this
           // looks like a box gf_bs_seek ( one , buffer + 8 + 20 + 4 ) ; a =
           // gf_bs_read_u8 ( one ) ; ses = gf_bs_read_u8 ( one ) ; c =
           // gf_bs_read_u8 ( one ) ; err = gf_bs_read_u8 ( one ) ; v = 0 ; if (
           // isalnum ( a ) ) v ++ ; if ( isalnum ( ses ) ) v ++ ; if ( isalnum
           // ( c ) ) v ++ ; if ( isalnum ( err ) ) v ++ ; if ( v > 2 ) ptr ->
           // is_qtff = 0 ; } gf_bs_seek ( one , buffer ) ; read_property =
           // gf_isom_audio_sample_entry_read ( ( GF_AudioSampleEntryBox * ) s ,
           // one ) ; if ( read_property ) return read_property ; pos =
           // gf_bs_get_position ( one ) ; size = ( u32 ) s -> size ; //when
           // cookie is set on bs, always convert qtff-style mp4a to
           // isobmff-style //since the conversion is done in addBox and we
           // don't have the bitstream there (arg...), flag the box if (
           // gf_bs_get_cookie ( one ) ) { ptr -> is_qtff |= 1 << 16 ; }
           // read_property = gf_isom_box_array_read ( s , one ,
           // audio_sample_entry_AddBox ) ; if ( ! read_property ) return GF_OK
           // ; if ( size < 8 ) return GF_ISOM_INVALID_FILE ; /*hack for some
           // weird files (possibly recorded with live.com tools, needs further
           // investigations)*/ gf_bs_seek ( one , pos ) ; diff = ( char * )
           // gf_malloc ( sizeof ( char ) * size ) ; gf_bs_read_data ( one ,
           // diff , size ) ; for ( i = 0 ; i < size - 8 ; i ++ ) { if ( GF_4CC
           // ( ( u32 ) diff [ i + 4 ] , ( u8 ) diff [ i + 5 ] , ( u8 ) diff [ i
           // + 6 ] , ( u8 ) diff [ i + 7 ] ) == GF_ISOM_BOX_TYPE_ESDS ) {
           // extern Bool nbytes ; GF_BitStream * mybs = gf_bs_new ( diff + i ,
           // size - i , GF_BITSTREAM_READ ) ; if ( ptr -> esd ) { if ( ! nbytes
           // ) gf_isom_box_del ( ( GF_Box * ) ptr -> esd ) ; ptr -> esd = NULL
           // ; } read_property = gf_isom_box_parse ( ( GF_Box * * ) & ptr ->
           // esd , mybs ) ; if ( read_property == GF_OK ) {
           // gf_isom_box_add_for_dump_mode ( ( GF_Box * ) ptr , ( GF_Box * )
           // ptr -> esd ) ; } else if ( ptr -> esd ) { gf_isom_box_del ( (
           // GF_Box * ) ptr -> esd ) ; ptr -> esd = NULL ; } gf_bs_del ( mybs )
           // ; break ; } } gf_free ( diff ) ; return read_property ; }