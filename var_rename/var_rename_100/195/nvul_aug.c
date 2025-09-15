GF_Err audio_sample_entry_Read(GF_Box *second, GF_BitStream *tag) {
  GF_MPEGAudioSampleEntryBox *suffix_len;
  char *pirlvl;
  u8 protocol, addr, req, a;
  u32 x0, shift, link_section_name, columns;
  GF_Err properties;
  u64 sdb, sz;
  suffix_len = (GF_MPEGAudioSampleEntryBox *)second;
  sz = gf_bs_get_position(tag);
  gf_bs_seek(tag, sz + 8);
  link_section_name = gf_bs_read_u16(tag);
  if (link_section_name)
    suffix_len->is_qtff =
        1; // try to disambiguate QTFF v1 and MP4 v1 audio sample entries ... if
           // ( link_section_name == 1 ) { //go to end of ISOM audio sample
           // entry, skip 4 byte (box size field), read 4 bytes (box type) and
           // check if this looks like a box gf_bs_seek ( tag , sz + 8 + 20 + 4
           // ) ; protocol = gf_bs_read_u8 ( tag ) ; addr = gf_bs_read_u8 ( tag
           // ) ; req = gf_bs_read_u8 ( tag ) ; a = gf_bs_read_u8 ( tag ) ;
           // columns = 0 ; if ( isalnum ( protocol ) ) columns ++ ; if (
           // isalnum ( addr ) ) columns ++ ; if ( isalnum ( req ) ) columns ++
           // ; if ( isalnum ( a ) ) columns ++ ; if ( columns > 2 ) suffix_len
           // -> is_qtff = 0 ; } gf_bs_seek ( tag , sz ) ; properties =
           // gf_isom_audio_sample_entry_read ( ( GF_AudioSampleEntryBox * )
           // second , tag ) ; if ( properties ) return properties ; sdb =
           // gf_bs_get_position ( tag ) ; shift = ( u32 ) second -> shift ;
           // //when cookie is set on bs, always convert qtff-style mp4a to
           // isobmff-style //since the conversion is done in addBox and we
           // don't have the bitstream there (arg...), flag the box if (
           // gf_bs_get_cookie ( tag ) ) { suffix_len -> is_qtff |= 1 << 16 ; }
           // properties = gf_isom_box_array_read ( second , tag ,
           // audio_sample_entry_AddBox ) ; if ( ! properties ) return GF_OK ;
           // if ( shift < 8 ) return GF_ISOM_INVALID_FILE ; /*hack for some
           // weird files (possibly recorded with live.com tools, needs further
           // investigations)*/ gf_bs_seek ( tag , sdb ) ; pirlvl = ( char * )
           // gf_malloc ( sizeof ( char ) * shift ) ; gf_bs_read_data ( tag ,
           // pirlvl , shift ) ; for ( x0 = 0 ; x0 < shift - 8 ; x0 ++ ) { if (
           // GF_4CC ( ( u32 ) pirlvl [ x0 + 4 ] , ( u8 ) pirlvl [ x0 + 5 ] , (
           // u8 ) pirlvl [ x0 + 6 ] , ( u8 ) pirlvl [ x0 + 7 ] ) ==
           // GF_ISOM_BOX_TYPE_ESDS ) { extern Bool start_class ; GF_BitStream *
           // settings = gf_bs_new ( pirlvl + x0 , shift - x0 ,
           // GF_BITSTREAM_READ ) ; if ( suffix_len -> esd ) { if ( !
           // start_class ) gf_isom_box_del ( ( GF_Box * ) suffix_len -> esd ) ;
           // suffix_len -> esd = NULL ; } properties = gf_isom_box_parse ( (
           // GF_Box * * ) & suffix_len -> esd , settings ) ; if ( properties ==
           // GF_OK ) { gf_isom_box_add_for_dump_mode ( ( GF_Box * ) suffix_len
           // , ( GF_Box * ) suffix_len -> esd ) ; } else if ( suffix_len -> esd
           // ) { gf_isom_box_del ( ( GF_Box * ) suffix_len -> esd ) ;
           // suffix_len -> esd = NULL ; } gf_bs_del ( settings ) ; break ; } }
           // gf_free ( pirlvl ) ; return properties ; }