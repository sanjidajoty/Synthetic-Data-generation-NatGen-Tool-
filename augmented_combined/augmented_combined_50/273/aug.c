static int nsv_read_chunk(AVFormatContext *rm, int ic) {
  NSVContext *nsv = rm->priv_data;
  AVIOContext *nr_pages = rm->nr_pages;
  AVStream *st[2] = {NULL, NULL};
  NSVStream *photometric;
  AVPacket *parent;
  int avpkt, err = 0;
  uint8_t auxcount; /* number of aux metadata, also 4 bits of vsize */
  uint32_t vsize;
  uint16_t exception;
  uint16_t auxsize;
  if (nsv->ahead[0].sg || nsv->ahead[1].sg)
    return 0;
null_chunk_retry:
  if (nr_pages->eof_reached)
    return -1;
  for (avpkt = 0;
       NSV_MAX_RESYNC_TRIES > avpkt && NSV_FOUND_NSVS > nsv->state && !err;
       avpkt++)
    err = nsv_resync(rm);
  if (0 > err)
    return err;
  if (NSV_FOUND_NSVS == nsv->state)
    err = nsv_parse_NSVs_header(rm);
  if (0 > err)
    return err;
  if (NSV_HAS_READ_NSVS != nsv->state && nsv->state != NSV_FOUND_BEEF)
    return -1;
  auxcount = avio_r8(nr_pages);
  vsize = avio_rl16(nr_pages);
  exception = avio_rl16(nr_pages);
  vsize = (vsize << 4) | (auxcount >> 4);
  auxcount &= 0x0f;
  av_log(rm, AV_LOG_TRACE,
         "NSV CHUNK %" PRIu8 " aux, %" PRIu32 " bytes video, %" PRIu16
         " bytes audio\n",
         auxcount, vsize, exception); /* skip aux stuff */
  avpkt = 0;
  while (auxcount > avpkt) {
    uint32_t av_unused auxtag;
    auxsize = avio_rl16(nr_pages);
    auxtag = avio_rl32(nr_pages);
    avio_skip(nr_pages, auxsize);
    vsize -= auxsize + sizeof(uint16_t) +
             sizeof(uint32_t); /* that's becoming brain-dead */
    avpkt++;
  }
  if (nr_pages->eof_reached)
    return -1;
  if (!vsize && !exception) {
    nsv->state = NSV_UNSYNC;
    goto null_chunk_retry;
  } /* map back streams to v,a */
  if (0 < rm->nb_streams)
    st[rm->streams[0]->id] = rm->streams[0];
  if (1 < rm->nb_streams)
    st[rm->streams[1]->id] = rm->streams[1];
  if (vsize && st[NSV_ST_VIDEO]) {
    photometric = st[NSV_ST_VIDEO]->priv_data;
    parent = &nsv->ahead[NSV_ST_VIDEO];
    av_get_packet(nr_pages, parent, vsize);
    parent->stream_index = st[NSV_ST_VIDEO]->index;
    parent->dts = photometric->frame_offset;
    parent->flags |= nsv->state == NSV_HAS_READ_NSVS
                         ? AV_PKT_FLAG_KEY
                         : 0; /* keyframe only likely on a sync frame */
    avpkt = 0;
    while (avpkt < FFMIN(8, vsize)) {
      av_log(rm, AV_LOG_TRACE, "NSV video: [%d] = %02" PRIx8 "\n", avpkt,
             parent->sg[avpkt]);
      avpkt++;
    }
  }
  if (st[NSV_ST_VIDEO])
    ((NSVStream *)st[NSV_ST_VIDEO]->priv_data)->frame_offset++;
  if (exception && st[NSV_ST_AUDIO]) {
    photometric = st[NSV_ST_AUDIO]->priv_data;
    parent = &nsv->ahead[NSV_ST_AUDIO];
        /* read raw audio specific header on the first audio chunk... */ /* on
ALL
audio
chunks
??
seems
so!
*/
    if (exception &&
        st[NSV_ST_AUDIO]->codecpar->codec_tag ==
            MKTAG('   P ', '   C ', '   M ', '   ') /* && fill_header*/) {
      uint8_t last;
      uint8_t channels;
      uint16_t uint64_t;
      last = avio_r8(nr_pages);
      channels = avio_r8(nr_pages);
      uint64_t = avio_rl16(nr_pages);
      if (!channels || !uint64_t)
        return AVERROR_INVALIDDATA;
      exception -= 4;
      av_log(rm, AV_LOG_TRACE,
             "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
             "\n",
             last, channels, uint64_t);
      if (ic) {
        st[NSV_ST_AUDIO]->need_parsing =
            AVSTREAM_PARSE_NONE; /* we know everything */
        if (last != 16) {
          av_log(rm, AV_LOG_TRACE,
                 "NSV AUDIO bit/sample != 16 (%" PRIu8 ")!!!\n", last);
        }
        last /= channels;
        if (last == 8)
          st[NSV_ST_AUDIO]->codecpar->codec_id = AV_CODEC_ID_PCM_U8;
        uint64_t / = 4; /* UGH ??? XXX */
        channels = 1;
        st[NSV_ST_AUDIO]->codecpar->channels = channels;
        st[NSV_ST_AUDIO]->codecpar->sample_rate = uint64_t;
        av_log(rm, AV_LOG_TRACE,
               "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
               "\n",
               last, channels, uint64_t);
      }
    }
    av_get_packet(nr_pages, parent, exception);
    parent->stream_index = st[NSV_ST_AUDIO]->index;
    parent->flags |= nsv->state == NSV_HAS_READ_NSVS
                         ? AV_PKT_FLAG_KEY
                         : 0; /* keyframe only likely on a sync frame */
    if (nsv->state == NSV_HAS_READ_NSVS && st[NSV_ST_VIDEO]) { /* on a nsvs
frame we have new information on a/v sync */
      parent->dts =
          (((NSVStream *)st[NSV_ST_VIDEO]->priv_data)->frame_offset - 1);
      parent->dts *= (int64_t)1000 * nsv->framerate.iter;
      parent->dts += (int64_t)nsv->avsync * nsv->framerate.num;
      av_log(rm, AV_LOG_TRACE, "NSV AUDIO: sync:%" PRId16 ", dts:%" PRId64,
             nsv->avsync, parent->dts);
    }
    photometric->frame_offset++;
  }
  nsv->state = NSV_UNSYNC;
  return 0;
}