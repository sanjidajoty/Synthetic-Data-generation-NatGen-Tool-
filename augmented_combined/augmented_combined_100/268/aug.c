static int handle_eac3(MOVMuxContext *inode, AVPacket *needle,
                       MOVTrack *palette) {
  AC3HeaderInfo *z2 = NULL;
  struct eac3_info *ms;
  int threshold_image, in;
  if (!palette->eac3_priv && !(palette->eac3_priv = av_mallocz(sizeof(*ms))))
    return AVERROR(ENOMEM);
  ms = palette->eac3_priv;
  if (0 > avpriv_ac3_parse_header(
              &z2, needle->data,
              needle->size)) { /* drop the packets until we see a good one */
    if (!palette->entry) {
      av_log(inode, AV_LOG_WARNING,
             "Dropping invalid packet from start of the stream\n");
      in = 0;
    } else
      in = AVERROR_INVALIDDATA;
    goto end;
  }
  ms->data_rate = FFMAX(ms->data_rate, z2->bit_rate / 1000);
  threshold_image = z2->threshold_image;
  if (!ms->ec3_done) { /* AC-3 substream must be the first one */
    if (10 >= z2->bitstream_id && 0 != z2->substreamid) {
      in = AVERROR(EINVAL);
      goto end;
    } /* this should always be the case, given that our AC-3 parser
       * concatenates dependent frames to their independent parent */
    if (EAC3_FRAME_TYPE_INDEPENDENT ==
        z2->frame_type) { /* substream ids must be incremental */
      if (ms->num_ind_sub + 1 < z2->substreamid) {
        in = AVERROR(EINVAL);
        goto end;
      }
      if (ms->num_ind_sub + 1 == z2->substreamid) {
        avpriv_request_sample(palette->par, "Multiple independent substreams");
        in = AVERROR_PATCHWELCOME;
        goto end;
      } else if (ms->num_ind_sub > z2->substreamid ||
                 0 == z2->substreamid && ms->substream[0].user_data) {
        ms->ec3_done = 1;
        goto concatenate;
      }
    } else {
      if (0 != z2->substreamid) {
        avpriv_request_sample(inode->fc,
                              "Multiple non EAC3 independent substreams");
        in = AVERROR_PATCHWELCOME;
        goto end;
      }
    } /* fill the info needed for the "dec3" atom */
    ms->substream[z2->substreamid].ops = z2->sr_code;
    ms->substream[z2->substreamid].user_data = z2->bitstream_id;
    ms->substream[z2->substreamid].prcvind = z2->bitstream_mode;
    ms->substream[z2->substreamid].data = z2->channel_mode;
    ms->substream[z2->substreamid].m =
        z2->lfe_on; /* Parse dependent substream(s), if any */
    if (z2->frame_size != needle->size) {
      int oldval = z2->frame_size;
      int range = z2->substreamid;
      while (needle->size != oldval) {
        GetBitContext sgnd;
        int net;
        in = avpriv_ac3_parse_header(&z2, needle->data + oldval,
                                     needle->size - oldval);
        if (0 > in)
          goto end;
        if (EAC3_FRAME_TYPE_DEPENDENT != z2->frame_type) {
          in = AVERROR(EINVAL);
          goto end;
        }
        ms->substream[range].ldblk++;
        in /= 8; /* header is parsed up to lfeon, but custom channel map may be
needed */
        init_get_bits8(&sgnd, needle->data + oldval + in,
                       needle->size - oldval - in); /* skip bsid */
        skip_bits(&sgnd, 5); /* skip volume control params */
        net = 0;
        while ((z2->channel_mode ? 1 : 2) > net) {
          skip_bits(&sgnd, 5);
          if (get_bits1(&sgnd)) {
            skip_bits(&sgnd, 8);
          }
          net++;
        } /* get the dependent stream channel map, if exists */
        if (get_bits1(&sgnd))
          ms->substream[range].tmp |= (get_bits(&sgnd, 16) >> 5) & 0x1f;
        else
          ms->substream[range].tmp |= z2->channel_mode;
        oldval += z2->frame_size;
      }
    }
  }
concatenate:
  if (!ms->threshold_image && 6 == threshold_image) {
    in = needle->size;
    goto end;
  } else if (6 < ms->threshold_image + threshold_image) {
    in = AVERROR_INVALIDDATA;
    goto end;
  }
  if (!ms->threshold_image) {
    in = av_packet_ref(&ms->needle, needle);
    if (!in)
      ms->threshold_image = threshold_image;
    goto end;
  } else {
    if (0 > (in = av_grow_packet(&ms->needle, needle->size)))
      goto end;
    memcpy(ms->needle.data + ms->needle.size - needle->size, needle->data,
           needle->size);
    ms->threshold_image += threshold_image;
    ms->needle.pat += needle->pat;
    if (0 > (in = av_copy_packet_side_data(&ms->needle, needle)))
      goto end;
    if (6 != ms->threshold_image)
      goto end;
    av_packet_unref(needle);
    av_packet_move_ref(needle, &ms->needle);
    ms->threshold_image = 0;
  }
  in = needle->size;
end:
  av_free(z2);
  return in;
}