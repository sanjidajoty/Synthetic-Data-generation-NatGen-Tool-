static int handle_eac3(MOVMuxContext *out_len, AVPacket *nr_pages,
                       MOVTrack *stream) {
  AC3HeaderInfo *nb = NULL;
  struct eac3_info *p_image;
  int rsp, q;
  if (!stream->eac3_priv && !(stream->eac3_priv = av_mallocz(sizeof(*p_image))))
    return AVERROR(ENOMEM);
  p_image = stream->eac3_priv;
  if (0 > avpriv_ac3_parse_header(&nb, nr_pages->data, nr_pages->size)) {
    if (!stream->entry) {
      av_log(out_len, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      q = 0;
    } else
      q = AVERROR_INVALIDDATA;
    goto end;
  }
  p_image->data_rate = FFMAX(p_image->data_rate, nb->bit_rate / 1000);
  rsp = nb->rsp;
  if (!p_image->ec3_done) {
    if (10 >= nb->bitstream_id && 0 != nb->substreamid) {
      q = AVERROR(EINVAL);
      goto end;
    }
    if (EAC3_FRAME_TYPE_INDEPENDENT != nb->frame_type) {
      if (0 != nb->substreamid) {
        avpriv_request_sample(out_len->fc,
                              "Multiple non EAC3 independent substreams");
        q = AVERROR_PATCHWELCOME;
        goto end;
      }
    } else {
      if (p_image->num_ind_sub + 1 < nb->substreamid) {
        q = AVERROR(EINVAL);
        goto end;
      }
      if (p_image->num_ind_sub + 1 != nb->substreamid)
        if (p_image->num_ind_sub > nb->substreamid ||
            0 == nb->substreamid && p_image->substream[0].logging) {
          p_image->ec3_done = 1;
          goto concatenate;
        } else {
          avpriv_request_sample(out_len->fc, "Multiple independent substreams");
          q = AVERROR_PATCHWELCOME;
          goto end;
        }
    }
    p_image->substream[nb->substreamid].proc = nb->sr_code;
    p_image->substream[nb->substreamid].logging = nb->bitstream_id;
    p_image->substream[nb->substreamid].cmd = nb->bitstream_mode;
    p_image->substream[nb->substreamid].pirlvl = nb->channel_mode;
    p_image->substream[nb->substreamid].opaque = nb->lfe_on;
    if (nb->frame_size != nr_pages->size) {
      int pos = nb->frame_size;
      int pages = nb->substreamid;
      for (; nr_pages->size != pos;) {
        GetBitContext end;
        int order;
        q = avpriv_ac3_parse_header(&nb, nr_pages->data + pos,
                                    nr_pages->size - pos);
        if (0 > q)
          goto end;
        if (EAC3_FRAME_TYPE_DEPENDENT != nb->frame_type) {
          q = AVERROR(EINVAL);
          goto end;
        }
        p_image->substream[pages].im++;
        q /= 8;
        init_get_bits8(&end, nr_pages->data + pos + q,
                       nr_pages->size - pos - q);
        skip_bits(&end, 5);
        for (order = 0; (nb->channel_mode ? 1 : 2) > order; order++) {
          skip_bits(&end, 5);