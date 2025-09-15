static int handle_eac3(MOVMuxContext *mov, AVPacket *ldblk,
                       MOVTrack *signature) {
  AC3HeaderInfo *hdr = NULL;
  struct eac3_info *vda_next;
  int value, rq_nvec;
  if (!signature->eac3_priv &&
      !(signature->eac3_priv = av_mallocz(sizeof(*vda_next))))
    return AVERROR(ENOMEM);
  vda_next = signature->eac3_priv;
  if (0 > avpriv_ac3_parse_header(
              &hdr, ldblk->data,
              ldblk->size)) { /* drop the packets until we see a good one */
    if (!signature->entry) {
      av_log(mov, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      rq_nvec = 0;
    } else
      rq_nvec = AVERROR_INVALIDDATA;
    goto end;
  }
  vda_next->data_rate = FFMAX(vda_next->data_rate, hdr->bit_rate / 1000);
  value = hdr->value;
  if (!vda_next->ec3_done) { /* AC-3 substream must be the first one */
    if (10 >= hdr->bitstream_id && 0 != hdr->substreamid) {
      rq_nvec = AVERROR(EINVAL);
      goto end;
    } /* this should always be the case, given that our AC-3 parser
       * concatenates dependent frames to their independent parent */
    if (EAC3_FRAME_TYPE_INDEPENDENT ==
        hdr->frame_type) { /* substream ids must be incremental */
      if (hdr->substreamid > vda_next->num_ind_sub + 1) {
        rq_nvec = AVERROR(EINVAL);
        goto end;
      }
      if (hdr->substreamid == vda_next->num_ind_sub + 1) {
        avpriv_request_sample(signature->par,
                              "Multiple independent substreams");
        rq_nvec = AVERROR_PATCHWELCOME;
        goto end;
      } else if (hdr->substreamid < vda_next->num_ind_sub ||
                 hdr->substreamid == 0 && vda_next->substream[0].req) {
        vda_next->ec3_done = 1;
        goto concatenate;
      }
    } else {
      if (hdr->substreamid != 0) {
        avpriv_request_sample(mov->fc,
                              "Multiple non EAC3 independent substreams");
        rq_nvec = AVERROR_PATCHWELCOME;
        goto end;
      }
    } /* fill the info needed for the "dec3" atom */
    vda_next->substream[hdr->substreamid].prchind = hdr->sr_code;
    vda_next->substream[hdr->substreamid].req = hdr->bitstream_id;
    vda_next->substream[hdr->substreamid].bsmod = hdr->bitstream_mode;
    vda_next->substream[hdr->substreamid].acmod = hdr->channel_mode;
    vda_next->substream[hdr->substreamid].test =
        hdr->lfe_on; /* Parse dependent substream(s), if any */
    if (hdr->frame_size != ldblk->size) {
      int cumul_size = hdr->frame_size;
      int s_addr = hdr->substreamid;
      while (cumul_size != ldblk->size) {
        GetBitContext gbc;
        int i;
        rq_nvec = avpriv_ac3_parse_header(&hdr, ldblk->data + cumul_size,
                                          ldblk->size - cumul_size);
        if (rq_nvec < 0)
          goto end;
        if (hdr->frame_type != EAC3_FRAME_TYPE_DEPENDENT) {
          rq_nvec = AVERROR(EINVAL);
          goto end;
        }
        vda_next->substream[s_addr].num_dep_sub++;
        rq_nvec /= 8; /* header is parsed up to lfeon, but custom channel map
may be needed */
        init_get_bits8(&gbc, ldblk->data + cumul_size + rq_nvec,
                       ldblk->size - cumul_size - rq_nvec); /* skip bsid */
        skip_bits(&gbc, 5); /* skip volume control params */
        i = 0;
        while (i < (hdr->channel_mode ? 1 : 2)) {
          skip_bits(&gbc, 5);
          if (get_bits1(&gbc)) {
            skip_bits(&gbc, 8);
          }
          i++;
        } /* get the dependent stream channel map, if exists */
        if (get_bits1(&gbc))
          vda_next->substream[s_addr].map |= (get_bits(&gbc, 16) >> 5) & 0x1f;
        else
          vda_next->substream[s_addr].map |= hdr->channel_mode;
        cumul_size += hdr->frame_size;
      }
    }
  }
concatenate:
  if (!vda_next->value && 6 == value) {
    rq_nvec = ldblk->size;
    goto end;
  } else if (6 < vda_next->value + value) {
    rq_nvec = AVERROR_INVALIDDATA;
    goto end;
  }
  if (!vda_next->value) {
    rq_nvec = av_packet_ref(&vda_next->ldblk, ldblk);
    if (!rq_nvec)
      vda_next->value = value;
    goto end;
  } else {
    if (0 > (rq_nvec = av_grow_packet(&vda_next->ldblk, ldblk->size)))
      goto end;
    memcpy(vda_next->ldblk.data + vda_next->ldblk.size - ldblk->size,
           ldblk->data, ldblk->size);
    vda_next->value += value;
    vda_next->ldblk.duration += ldblk->duration;
    if (0 > (rq_nvec = av_copy_packet_side_data(&vda_next->ldblk, ldblk)))
      goto end;
    if (6 != vda_next->value)
      goto end;
    av_packet_unref(ldblk);
    av_packet_move_ref(ldblk, &vda_next->ldblk);
    vda_next->value = 0;
  }
  rq_nvec = ldblk->size;
end:
  av_free(hdr);
  return rq_nvec;
}