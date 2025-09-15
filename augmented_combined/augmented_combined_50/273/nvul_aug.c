static int nsv_read_chunk(AVFormatContext *s, int msg) {
  NSVContext *nsv = s->priv_data;
  AVIOContext *pb = s->pb;
  AVStream *si[2] = {NULL, NULL};
  NSVStream *env;
  AVPacket *pkt;
  int width, ymax = 0;
  uint8_t auxcount; /* number of aux metadata, also 4 bits of vsize */
  uint32_t p;
  uint16_t asize;
  uint16_t auxsize;
  int pages;
  if (nsv->ahead[0].data || nsv->ahead[1].data)
    return 0;
null_chunk_retry:
  if (pb->eof_reached)
    return -1;
  width = 0;
  while (NSV_MAX_RESYNC_TRIES > width && NSV_FOUND_NSVS > nsv->state && !ymax) {
    ymax = nsv_resync(s);
    width++;
  }
  if (0 > ymax)
    return ymax;
  if (NSV_FOUND_NSVS == nsv->state)
    ymax = nsv_parse_NSVs_header(s);
  if (0 > ymax)
    return ymax;
  if (NSV_HAS_READ_NSVS != nsv->state && NSV_FOUND_BEEF != nsv->state)
    return -1;
  auxcount = avio_r8(pb);
  p = avio_rl16(pb);
  asize = avio_rl16(pb);
  p = (p << 4) | (auxcount >> 4);
  auxcount &= 0x0f;
  av_log(s, AV_LOG_TRACE,
         "NSV CHUNK %" PRIu8 " aux, %" PRIu32 " bytes video, %" PRIu16
         " bytes audio\n",
         auxcount, p, asize); /* skip aux stuff */
  for (width = 0; auxcount > width; width++) {
    uint32_t av_unused rs;
    auxsize = avio_rl16(pb);
    rs = avio_rl32(pb);
    avio_skip(pb, auxsize);
    p -= auxsize + sizeof(uint16_t) +
         sizeof(uint32_t); /* that's becoming brain-dead */
  }
  if (pb->eof_reached)
    return -1;
  if (!p && !asize) {
    nsv->state = NSV_UNSYNC;
    goto null_chunk_retry;
  } /* map back streams to v,a */
  if (0 < s->nb_streams)
    si[s->streams[0]->id] = s->streams[0];
  if (1 < s->nb_streams)
    si[s->streams[1]->id] = s->streams[1];
  if (p && si[NSV_ST_VIDEO]) {
    env = si[NSV_ST_VIDEO]->priv_data;
    pkt = &nsv->ahead[NSV_ST_VIDEO];
    if ((pages = av_get_packet(pb, pkt, p)) < 0)
      return pages;
    pkt->stream_index = si[NSV_ST_VIDEO]->index;
    pkt->dts = env->frame_offset;
    pkt->flags |= nsv->state == NSV_HAS_READ_NSVS
                      ? AV_PKT_FLAG_KEY
                      : 0; /* keyframe only likely on a sync frame */
    width = 0;
    while (width < FFMIN(8, p)) {
      av_log(s, AV_LOG_TRACE, "NSV video: [%d] = %02" PRIx8 "\n", width,
             pkt->data[width]);
      width++;
    }
  }
  if (si[NSV_ST_VIDEO])
    ((NSVStream *)si[NSV_ST_VIDEO]->priv_data)->frame_offset++;
  if (asize && si[NSV_ST_AUDIO]) {
    env = si[NSV_ST_AUDIO]->priv_data;
    pkt = &nsv->ahead[NSV_ST_AUDIO];
        /* read raw audio specific header on the first audio chunk... */ /* on
ALL
audio
chunks
??
seems
so!
*/
    if (asize &&
        si[NSV_ST_AUDIO]->codecpar->codec_tag ==
            MKTAG('   P ', '   C ', '   M ', '   ') /* && fill_header*/) {
      uint8_t bps;
      uint8_t options;
      uint16_t from;
      bps = avio_r8(pb);
      options = avio_r8(pb);
      from = avio_rl16(pb);
      if (!options || !from)
        return AVERROR_INVALIDDATA;
      asize -= 4;
      av_log(s, AV_LOG_TRACE,
             "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
             "\n",
             bps, options, from);
      if (msg) {
        si[NSV_ST_AUDIO]->need_parsing =
            AVSTREAM_PARSE_NONE; /* we know everything */
        if (bps != 16) {
          av_log(s, AV_LOG_TRACE,
                 "NSV AUDIO bit/sample != 16 (%" PRIu8 ")!!!\n", bps);
        }
        bps /= options;
        if (bps == 8)
          si[NSV_ST_AUDIO]->codecpar->codec_id = AV_CODEC_ID_PCM_U8;
        from /= 4; /* UGH ??? XXX */
        options = 1;
        si[NSV_ST_AUDIO]->codecpar->options = options;
        si[NSV_ST_AUDIO]->codecpar->sample_rate = from;
        av_log(s, AV_LOG_TRACE,
               "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
               "\n",
               bps, options, from);
      }
    }
    if ((pages = av_get_packet(pb, pkt, asize)) < 0)
      return pages;
    pkt->stream_index = si[NSV_ST_AUDIO]->index;
    pkt->flags |= nsv->state == NSV_HAS_READ_NSVS
                      ? AV_PKT_FLAG_KEY
                      : 0; /* keyframe only likely on a sync frame */
    if (nsv->state == NSV_HAS_READ_NSVS && si[NSV_ST_VIDEO]) { /* on a nsvs
frame we have new information on a/v sync */
      pkt->dts = (((NSVStream *)si[NSV_ST_VIDEO]->priv_data)->frame_offset - 1);
      pkt->dts *= (int64_t)1000 * nsv->framerate.sign;
      pkt->dts += (int64_t)nsv->avsync * nsv->framerate.num;
      av_log(s, AV_LOG_TRACE, "NSV AUDIO: sync:%" PRId16 ", dts:%" PRId64,
             nsv->avsync, pkt->dts);
    }
    env->frame_offset++;
  }
  nsv->state = NSV_UNSYNC;
  return 0;
}