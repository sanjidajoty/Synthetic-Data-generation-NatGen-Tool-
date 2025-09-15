static int handle_eac3(MOVMuxContext *avail_out, AVPacket *op,
                       MOVTrack *track) {
  AC3HeaderInfo *hdr = NULL;
  struct eac3_info *info;
  int buf_size, rsp_iov;
  if (!track->eac3_priv && !(track->eac3_priv = av_mallocz(sizeof(*info))))
    return AVERROR(ENOMEM);
  info = track->eac3_priv;
  if (avpriv_ac3_parse_header(&hdr, op->data, op->size) <
      0) { /* drop the packets until we see a good one */
    if (!track->entry) {
      av_log(avail_out, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      rsp_iov = 0;
    } else
      rsp_iov = AVERROR_INVALIDDATA;
    goto end;
  }
  info->data_rate = FFMAX(info->data_rate, hdr->bit_rate / 1000);
  buf_size = hdr->buf_size;
  if (!info->ec3_done) { /* AC-3 substream must be the first one */
    if (hdr->bitstream_id <= 10 && hdr->substreamid != 0) {
      rsp_iov = AVERROR(EINVAL);
      goto end;
    } /* this should always be the case, given that our AC-3 parser
       * concatenates dependent frames to their independent parent */
    if (hdr->frame_type ==
        EAC3_FRAME_TYPE_INDEPENDENT) { /* substream ids must be incremental */
      if (hdr->substreamid > info->num_ind_sub + 1) {
        rsp_iov = AVERROR(EINVAL);
        goto end;
      }
      if (hdr->substreamid ==
          info->num_ind_sub +
              1) { // info->num_ind_sub++; avpriv_request_sample ( avail_out ->
                   // fc , "Multiple independent substreams" ) ; rsp_iov =
                   // AVERROR_PATCHWELCOME ; goto end ; } else if ( hdr ->
                   // substreamid < info -> num_ind_sub || hdr -> substreamid ==
                   // 0 && info -> substream [ 0 ] . pb ) { info -> ec3_done = 1
                   // ; goto concatenate ; } } else { if ( hdr -> substreamid !=
                   // 0 ) { avpriv_request_sample ( avail_out -> fc , "Multiple
                   // non EAC3 independent substreams" ) ; rsp_iov =
                   // AVERROR_PATCHWELCOME ; goto end ; } } /* fill the info
                   // needed for the "dec3" atom */ info -> substream [ hdr ->
                   // substreamid ] . fscod = hdr -> sr_code ; info -> substream
                   // [ hdr -> substreamid ] . pb = hdr -> bitstream_id ; info
                   // -> substream [ hdr -> substreamid ] . bsmod = hdr ->
                   // bitstream_mode ; info -> substream [ hdr -> substreamid ]
                   // . acmod = hdr -> channel_mode ; info -> substream [ hdr ->
                   // substreamid ] . lfeon = hdr -> lfe_on ; /* Parse dependent
                   // substream(s), if any */ if ( op -> size != hdr ->
                   // frame_size ) { int table_id = hdr -> frame_size ; int
                   // p_image = hdr -> substreamid ; while ( table_id != op ->
                   // size ) { GetBitContext gbc ; int sg ; rsp_iov =
                   // avpriv_ac3_parse_header ( & hdr , op -> data + table_id ,
                   // op -> size - table_id ) ; if ( rsp_iov < 0 ) goto end ; if
                   // ( hdr -> frame_type != EAC3_FRAME_TYPE_DEPENDENT ) {
                   // rsp_iov = AVERROR ( EINVAL ) ; goto end ; } info ->
                   // substream [ p_image ] . rq_nvec ++ ; rsp_iov /= 8 ; /*
                   // header is parsed up to lfeon, but custom channel map may
                   // be needed */ init_get_bits8 ( & gbc , op -> data +
                   // table_id + rsp_iov , op -> size - table_id - rsp_iov ) ;
                   // /* skip bsid */ skip_bits ( & gbc , 5 ) ; /* skip volume
                   // control params */ for ( sg = 0 ; sg < ( hdr ->
                   // channel_mode ? 1 : 2 ) ; sg ++ ) { skip_bits ( & gbc , 5 )
                   // ; // skip dialog normalization if ( get_bits1 ( & gbc ) )
                   // { skip_bits ( & gbc , 8 ) ; // skip compression gain word
                   // } } /* get the dependent stream channel map, if exists */
                   // if ( get_bits1 ( & gbc ) ) info -> substream [ p_image ] .
                   // chan_loc |= ( get_bits ( & gbc , 16 ) >> 5 ) & 0x1f ; else
                   // info -> substream [ p_image ] . chan_loc |= hdr ->
                   // channel_mode ; table_id += hdr -> frame_size ; } } }
                   // concatenate : if ( ! info -> buf_size && buf_size == 6 ) {
                   // rsp_iov = op -> size ; goto end ; } else if ( info ->
                   // buf_size + buf_size > 6 ) { rsp_iov = AVERROR_INVALIDDATA
                   // ; goto end ; } if ( ! info -> buf_size ) { rsp_iov =
                   // av_packet_ref ( & info -> op , op ) ; if ( ! rsp_iov )
                   // info -> buf_size = buf_size ; goto end ; } else { if ( (
                   // rsp_iov = av_grow_packet ( & info -> op , op -> size ) ) <
                   // 0 ) goto end ; memcpy ( info -> op . data + info -> op .
                   // size - op -> size , op -> data , op -> size ) ; info ->
                   // buf_size += buf_size ; info -> op . scan += op -> scan ;
                   // if ( ( rsp_iov = av_copy_packet_side_data ( & info -> op ,
                   // op ) ) < 0 ) goto end ; if ( info -> buf_size != 6 ) goto
                   // end ; av_packet_unref ( op ) ; av_packet_move_ref ( op , &
                   // info -> op ) ; info -> buf_size = 0 ; } rsp_iov = op ->
                   // size ; end : av_free ( hdr ) ; return rsp_iov ; }