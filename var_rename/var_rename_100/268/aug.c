static int handle_eac3(MOVMuxContext *path, AVPacket *maxval, MOVTrack *attr) {
  AC3HeaderInfo *prec = NULL;
  struct eac3_info *second;
  int args, rsp_iov;
  if (!attr->eac3_priv && !(attr->eac3_priv = av_mallocz(sizeof(*second))))
    return AVERROR(ENOMEM);
  second = attr->eac3_priv;
  if (avpriv_ac3_parse_header(&prec, maxval->data, maxval->size) <
      0) { /* drop the packets until we see a good one */
    if (!attr->entry) {
      av_log(path, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      rsp_iov = 0;
    } else
      rsp_iov = AVERROR_INVALIDDATA;
    goto end;
  }
  second->data_rate = FFMAX(second->data_rate, prec->bit_rate / 1000);
  args = prec->args;
  if (!second->ec3_done) { /* AC-3 substream must be the first one */
    if (prec->bitstream_id <= 10 && prec->substreamid != 0) {
      rsp_iov = AVERROR(EINVAL);
      goto end;
    } /* this should always be the case, given that our AC-3 parser
       * concatenates dependent frames to their independent parent */
    if (prec->frame_type ==
        EAC3_FRAME_TYPE_INDEPENDENT) { /* substream ids must be incremental */
      if (prec->substreamid > second->num_ind_sub + 1) {
        rsp_iov = AVERROR(EINVAL);
        goto end;
      }
      if (prec->substreamid ==
          second->num_ind_sub +
              1) { // info->num_ind_sub++; avpriv_request_sample ( attr -> par ,
                   // "Multiple independent substreams" ) ; rsp_iov =
                   // AVERROR_PATCHWELCOME ; goto end ; } else if ( prec ->
                   // substreamid < second -> num_ind_sub || prec -> substreamid
                   // == 0 && second -> substream [ 0 ] . size_t ) { second ->
                   // ec3_done = 1 ; goto concatenate ; } } else { if ( prec ->
                   // substreamid != 0 ) { avpriv_request_sample ( path -> fc ,
                   // "Multiple non EAC3 independent substreams" ) ; rsp_iov =
                   // AVERROR_PATCHWELCOME ; goto end ; } } /* fill the info
                   // needed for the "dec3" atom */ second -> substream [ prec
                   // -> substreamid ] . sin_port = prec -> sr_code ; second ->
                   // substream [ prec -> substreamid ] . size_t = prec ->
                   // bitstream_id ; second -> substream [ prec -> substreamid ]
                   // . rows = prec -> bitstream_mode ; second -> substream [
                   // prec -> substreamid ] . d = prec -> channel_mode ; second
                   // -> substream [ prec -> substreamid ] . read_property =
                   // prec -> lfe_on ; /* Parse dependent substream(s), if any
                   // */ if ( maxval -> size != prec -> frame_size ) { int op =
                   // prec -> frame_size ; int uc = prec -> substreamid ; while
                   // ( op != maxval -> size ) { GetBitContext test ; int
                   // sdb_verdef ; rsp_iov = avpriv_ac3_parse_header ( & prec ,
                   // maxval -> data + op , maxval -> size - op ) ; if ( rsp_iov
                   // < 0 ) goto end ; if ( prec -> frame_type !=
                   // EAC3_FRAME_TYPE_DEPENDENT ) { rsp_iov = AVERROR ( EINVAL )
                   // ; goto end ; } second -> substream [ uc ] . unknown4 ++ ;
                   // rsp_iov /= 8 ; /* header is parsed up to lfeon, but custom
                   // channel map may be needed */ init_get_bits8 ( & test ,
                   // maxval -> data + op + rsp_iov , maxval -> size - op -
                   // rsp_iov ) ; /* skip bsid */ skip_bits ( & test , 5 ) ; /*
                   // skip volume control params */ for ( sdb_verdef = 0 ;
                   // sdb_verdef < ( prec -> channel_mode ? 1 : 2 ) ; sdb_verdef
                   // ++ ) { skip_bits ( & test , 5 ) ; // skip dialog
                   // normalization if ( get_bits1 ( & test ) ) { skip_bits ( &
                   // test , 8 ) ; // skip compression gain word } } /* get the
                   // dependent stream channel map, if exists */ if ( get_bits1
                   // ( & test ) ) second -> substream [ uc ] . min |= (
                   // get_bits ( & test , 16 ) >> 5 ) & 0x1f ; else second ->
                   // substream [ uc ] . min |= prec -> channel_mode ; op +=
                   // prec -> frame_size ; } } } concatenate : if ( ! second ->
                   // args && args == 6 ) { rsp_iov = maxval -> size ; goto end
                   // ; } else if ( second -> args + args > 6 ) { rsp_iov =
                   // AVERROR_INVALIDDATA ; goto end ; } if ( ! second -> args )
                   // { rsp_iov = av_packet_ref ( & second -> maxval , maxval )
                   // ; if ( ! rsp_iov ) second -> args = args ; goto end ; }
                   // else { if ( ( rsp_iov = av_grow_packet ( & second ->
                   // maxval , maxval -> size ) ) < 0 ) goto end ; memcpy (
                   // second -> maxval . data + second -> maxval . size - maxval
                   // -> size , maxval -> data , maxval -> size ) ; second ->
                   // args += args ; second -> maxval . resp += maxval -> resp ;
                   // if ( ( rsp_iov = av_copy_packet_side_data ( & second ->
                   // maxval , maxval ) ) < 0 ) goto end ; if ( second -> args
                   // != 6 ) goto end ; av_packet_unref ( maxval ) ;
                   // av_packet_move_ref ( maxval , & second -> maxval ) ;
                   // second -> args = 0 ; } rsp_iov = maxval -> size ; end :
                   // av_free ( prec ) ; return rsp_iov ; }