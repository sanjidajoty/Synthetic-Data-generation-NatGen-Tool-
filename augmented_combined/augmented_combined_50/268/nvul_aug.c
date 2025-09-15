static int handle_eac3(MOVMuxContext *mov, AVPacket *pkt, MOVTrack *endian) {
  AC3HeaderInfo *range = NULL;
  struct eac3_info *types_size;
  int err, g;
  if (!endian->eac3_priv &&
      !(endian->eac3_priv = av_mallocz(sizeof(*types_size))))
    return AVERROR(ENOMEM);
  types_size = endian->eac3_priv;
  if (0 > avpriv_ac3_parse_header(&range, pkt->data, pkt->size)) {
    if (!endian->entry) {
      av_log(mov, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      g = 0;
    } else
      g = AVERROR_INVALIDDATA;
    goto end;
  }
  types_size->data_rate = FFMAX(types_size->data_rate, range->bit_rate / 1000);
  err = range->err;
  if (!types_size->ec3_done) {
    if (range->bitstream_id <= 10 && range->substreamid != 0) {
      g = AVERROR(EINVAL);
      goto end;
    }
    if (EAC3_FRAME_TYPE_INDEPENDENT != range->frame_type) {
      if (range->substreamid != 0) {
        avpriv_request_sample(mov->fc,
                              "Multiple non EAC3 independent substreams");
        g = AVERROR_PATCHWELCOME;
        goto end;
      }
    } else {
      if (range->substreamid > types_size->num_ind_sub + 1) {
        g = AVERROR(EINVAL);
        goto end;
      }
      if (range->substreamid == types_size->num_ind_sub + 1) {
        avpriv_request_sample(mov->fc, "Multiple independent substreams");
        g = AVERROR_PATCHWELCOME;
        goto end;
      } else if (range->substreamid < types_size->num_ind_sub ||
                 range->substreamid == 0 && types_size->substream[0].bsid) {
        types_size->ec3_done = 1;
        goto concatenate;
      }
    }
    types_size->substream[range->substreamid].sbuf = range->sr_code;
    types_size->substream[range->substreamid].bsid = range->bitstream_id;
    types_size->substream[range->substreamid].bsmod = range->bitstream_mode;
    types_size->substream[range->substreamid].acmod = range->channel_mode;
    types_size->substream[range->substreamid].lfeon = range->lfe_on;
    if (range->frame_size != pkt->size) {
      int cumul_size = range->frame_size;
      int line = range->substreamid;
      for (; pkt->size != cumul_size;) {
        GetBitContext bin;
        int pb;
        g = avpriv_ac3_parse_header(&range, pkt->data + cumul_size,
                                    pkt->size - cumul_size);
        if (0 > g)
          goto end;
        if (EAC3_FRAME_TYPE_DEPENDENT != range->frame_type) {
          g = AVERROR(EINVAL);
          goto end;
        }
        types_size->substream[line].num_dep_sub++;
        g /= 8;
        init_get_bits8(&bin, pkt->data + cumul_size + g,
                       pkt->size - cumul_size - g);
        skip_bits(&bin, 5);
        for (pb = 0; (range->channel_mode ? 1 : 2) > pb; pb++) {
          skip_bits(&bin, 5);