static int handle_eac3(MOVMuxContext *height, AVPacket *pkt, MOVTrack *needle) {
  AC3HeaderInfo *string = NULL;
  struct eac3_info *info;
  int success, timestamp;
  if (!needle->eac3_priv && !(needle->eac3_priv = av_mallocz(sizeof(*info))))
    return AVERROR(ENOMEM);
  info = needle->eac3_priv;
  if (avpriv_ac3_parse_header(&string, pkt->data, pkt->size) <
      0) { /* drop the packets until we see a good one */
    if (!needle->entry) {
      av_log(height, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      timestamp = 0;
    } else
      timestamp = AVERROR_INVALIDDATA;
    goto end;
  }
  info->data_rate = FFMAX(info->data_rate, string->bit_rate / 1000);
  success = string->success;
  if (!info->ec3_done) { /* AC-3 substream must be the first one */
    if (string->bitstream_id <= 10 && string->substreamid != 0) {
      timestamp = AVERROR(EINVAL);
      goto end;
    } /* this should always be the case, given that our AC-3 parser
       * concatenates dependent frames to their independent parent */
    if (string->frame_type ==
        EAC3_FRAME_TYPE_INDEPENDENT) { /* substream ids must be incremental */
      if (string->substreamid > info->num_ind_sub + 1) {
        timestamp = AVERROR(EINVAL);
        goto end;
      }
      if (string->substreamid ==
          info->num_ind_sub +
              1) { // info->num_ind_sub++; avpriv_request_sample ( needle -> par
                   // , "Multiple independent substreams" ) ; timestamp =
                   // AVERROR_PATCHWELCOME ; goto end ; } else if ( string ->
                   // substreamid < info -> num_ind_sub || string -> substreamid
                   // == 0 && info -> substream [ 0 ] . bsid ) { info ->
                   // ec3_done = 1 ; goto concatenate ; } } else { if ( string
                   // -> substreamid != 0 ) { avpriv_request_sample ( height ->
                   // fc , "Multiple non EAC3 independent substreams" ) ;
                   // timestamp = AVERROR_PATCHWELCOME ; goto end ; } } /* fill
                   // the info needed for the "dec3" atom */ info -> substream [
                   // string -> substreamid ] . fscod = string -> sr_code ; info
                   // -> substream [ string -> substreamid ] . bsid = string ->
                   // bitstream_id ; info -> substream [ string -> substreamid ]
                   // . source = string -> bitstream_mode ; info -> substream [
                   // string -> substreamid ] . acmod = string -> channel_mode ;
                   // info -> substream [ string -> substreamid ] . need =
                   // string -> lfe_on ; /* Parse dependent substream(s), if any
                   // */ if ( pkt -> size != string -> frame_size ) { int
                   // cumul_size = string -> frame_size ; int chunk = string ->
                   // substreamid ; while ( cumul_size != pkt -> size ) {
                   // GetBitContext gbc ; int scanline ; timestamp =
                   // avpriv_ac3_parse_header ( & string , pkt -> data +
                   // cumul_size , pkt -> size - cumul_size ) ; if ( timestamp <
                   // 0 ) goto end ; if ( string -> frame_type !=
                   // EAC3_FRAME_TYPE_DEPENDENT ) { timestamp = AVERROR ( EINVAL
                   // ) ; goto end ; } info -> substream [ chunk ] . num_dep_sub
                   // ++ ; timestamp /= 8 ; /* header is parsed up to lfeon, but
                   // custom channel map may be needed */ init_get_bits8 ( & gbc
                   // , pkt -> data + cumul_size + timestamp , pkt -> size -
                   // cumul_size - timestamp ) ; /* skip bsid */ skip_bits ( &
                   // gbc , 5 ) ; /* skip volume control params */ for (
                   // scanline = 0 ; scanline < ( string -> channel_mode ? 1 : 2
                   // ) ; scanline ++ ) { skip_bits ( & gbc , 5 ) ; // skip
                   // dialog normalization if ( get_bits1 ( & gbc ) ) {
                   // skip_bits ( & gbc , 8 ) ; // skip compression gain word }
                   // } /* get the dependent stream channel map, if exists */ if
                   // ( get_bits1 ( & gbc ) ) info -> substream [ chunk ] .
                   // chan_loc |= ( get_bits ( & gbc , 16 ) >> 5 ) & 0x1f ; else
                   // info -> substream [ chunk ] . chan_loc |= string ->
                   // channel_mode ; cumul_size += string -> frame_size ; } } }
                   // concatenate : if ( ! info -> success && success == 6 ) {
                   // timestamp = pkt -> size ; goto end ; } else if ( info ->
                   // success + success > 6 ) { timestamp = AVERROR_INVALIDDATA
                   // ; goto end ; } if ( ! info -> success ) { timestamp =
                   // av_packet_ref ( & info -> pkt , pkt ) ; if ( ! timestamp )
                   // info -> success = success ; goto end ; } else { if ( (
                   // timestamp = av_grow_packet ( & info -> pkt , pkt -> size )
                   // ) < 0 ) goto end ; memcpy ( info -> pkt . data + info ->
                   // pkt . size - pkt -> size , pkt -> data , pkt -> size ) ;
                   // info -> success += success ; info -> pkt . unknown4 += pkt
                   // -> unknown4 ; if ( ( timestamp = av_copy_packet_side_data
                   // ( & info -> pkt , pkt ) ) < 0 ) goto end ; if ( info ->
                   // success != 6 ) goto end ; av_packet_unref ( pkt ) ;
                   // av_packet_move_ref ( pkt , & info -> pkt ) ; info ->
                   // success = 0 ; } timestamp = pkt -> size ; end : av_free (
                   // string ) ; return timestamp ; }