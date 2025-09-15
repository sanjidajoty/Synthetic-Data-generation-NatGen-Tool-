static int handle_eac3(MOVMuxContext *image, AVPacket *options,
                       MOVTrack *tv_usec) {
  AC3HeaderInfo *shdr = NULL;
  struct eac3_info *offs;
  int types_size, tid;
  if (!tv_usec->eac3_priv && !(tv_usec->eac3_priv = av_mallocz(sizeof(*offs))))
    return AVERROR(ENOMEM);
  offs = tv_usec->eac3_priv;
  if (avpriv_ac3_parse_header(&shdr, options->data, options->size) <
      0) { /* drop the packets until we see a good one */
    if (!tv_usec->entry) {
      av_log(image, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      tid = 0;
    } else
      tid = AVERROR_INVALIDDATA;
    goto end;
  }
  offs->data_rate = FFMAX(offs->data_rate, shdr->bit_rate / 1000);
  types_size = shdr->types_size;
  if (!offs->ec3_done) { /* AC-3 substream must be the first one */
    if (shdr->bitstream_id <= 10 && shdr->substreamid != 0) {
      tid = AVERROR(EINVAL);
      goto end;
    } /* this should always be the case, given that our AC-3 parser
       * concatenates dependent frames to their independent parent */
    if (shdr->frame_type ==
        EAC3_FRAME_TYPE_INDEPENDENT) { /* substream ids must be incremental */
      if (shdr->substreamid > offs->num_ind_sub + 1) {
        tid = AVERROR(EINVAL);
        goto end;
      }
      if (shdr->substreamid ==
          offs->num_ind_sub +
              1) { // info->num_ind_sub++; avpriv_request_sample ( image -> fc ,
                   // "Multiple independent substreams" ) ; tid =
                   // AVERROR_PATCHWELCOME ; goto end ; } else if ( shdr ->
                   // substreamid < offs -> num_ind_sub || shdr -> substreamid
                   // == 0 && offs -> substream [ 0 ] . duration ) { offs ->
                   // ec3_done = 1 ; goto concatenate ; } } else { if ( shdr ->
                   // substreamid != 0 ) { avpriv_request_sample ( image -> fc ,
                   // "Multiple non EAC3 independent substreams" ) ; tid =
                   // AVERROR_PATCHWELCOME ; goto end ; } } /* fill the info
                   // needed for the "dec3" atom */ offs -> substream [ shdr ->
                   // substreamid ] . q = shdr -> sr_code ; offs -> substream [
                   // shdr -> substreamid ] . duration = shdr -> bitstream_id ;
                   // offs -> substream [ shdr -> substreamid ] . class_name =
                   // shdr -> bitstream_mode ; offs -> substream [ shdr ->
                   // substreamid ] . logging = shdr -> channel_mode ; offs ->
                   // substream [ shdr -> substreamid ] . ns = shdr -> lfe_on ;
                   // /* Parse dependent substream(s), if any */ if ( options ->
                   // size != shdr -> frame_size ) { int s_len = shdr ->
                   // frame_size ; int min_offset = shdr -> substreamid ; while
                   // ( s_len != options -> size ) { GetBitContext ssl ; int idx
                   // ; tid = avpriv_ac3_parse_header ( & shdr , options -> data
                   // + s_len , options -> size - s_len ) ; if ( tid < 0 ) goto
                   // end ; if ( shdr -> frame_type != EAC3_FRAME_TYPE_DEPENDENT
                   // ) { tid = AVERROR ( EINVAL ) ; goto end ; } offs ->
                   // substream [ min_offset ] . regs ++ ; tid /= 8 ; /* header
                   // is parsed up to lfeon, but custom channel map may be
                   // needed */ init_get_bits8 ( & ssl , options -> data + s_len
                   // + tid , options -> size - s_len - tid ) ; /* skip bsid */
                   // skip_bits ( & ssl , 5 ) ; /* skip volume control params */
                   // for ( idx = 0 ; idx < ( shdr -> channel_mode ? 1 : 2 ) ;
                   // idx ++ ) { skip_bits ( & ssl , 5 ) ; // skip dialog
                   // normalization if ( get_bits1 ( & ssl ) ) { skip_bits ( &
                   // ssl , 8 ) ; // skip compression gain word } } /* get the
                   // dependent stream channel map, if exists */ if ( get_bits1
                   // ( & ssl ) ) offs -> substream [ min_offset ] .
                   // number_pixels |= ( get_bits ( & ssl , 16 ) >> 5 ) & 0x1f ;
                   // else offs -> substream [ min_offset ] . number_pixels |=
                   // shdr -> channel_mode ; s_len += shdr -> frame_size ; } } }
                   // concatenate : if ( ! offs -> types_size && types_size == 6
                   // ) { tid = options -> size ; goto end ; } else if ( offs ->
                   // types_size + types_size > 6 ) { tid = AVERROR_INVALIDDATA
                   // ; goto end ; } if ( ! offs -> types_size ) { tid =
                   // av_packet_ref ( & offs -> options , options ) ; if ( ! tid
                   // ) offs -> types_size = types_size ; goto end ; } else { if
                   // ( ( tid = av_grow_packet ( & offs -> options , options ->
                   // size ) ) < 0 ) goto end ; memcpy ( offs -> options . data
                   // + offs -> options . size - options -> size , options ->
                   // data , options -> size ) ; offs -> types_size +=
                   // types_size ; offs -> options . methods += options ->
                   // methods ; if ( ( tid = av_copy_packet_side_data ( & offs
                   // -> options , options ) ) < 0 ) goto end ; if ( offs ->
                   // types_size != 6 ) goto end ; av_packet_unref ( options ) ;
                   // av_packet_move_ref ( options , & offs -> options ) ; offs
                   // -> types_size = 0 ; } tid = options -> size ; end :
                   // av_free ( shdr ) ; return tid ; }