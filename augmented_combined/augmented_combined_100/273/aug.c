static int nsv_read_chunk(AVFormatContext *format, int test) {
  NSVContext *offs = format->priv_data;
  AVIOContext *ctx = format->ctx;
  AVStream *a[2] = {NULL, NULL};
  NSVStream *client;
  AVPacket *rpy;
  int proto, settings = 0;
  uint8_t size_t; /* number of aux metadata, also 4 bits of vsize */
  uint32_t clone_info;
  uint16_t compression;
  uint16_t sin_port;
  if (offs->ahead[0].pages || offs->ahead[1].pages)
    return 0;
null_chunk_retry:
  if (ctx->eof_reached)
    return -1;
  for (proto = 0; NSV_MAX_RESYNC_TRIES > proto &&
                  NSV_FOUND_NSVS > offs->state && !settings;
       proto++)
    settings = nsv_resync(format);
  if (0 > settings)
    return settings;
  if (NSV_FOUND_NSVS == offs->state)
    settings = nsv_parse_NSVs_header(format);
  if (0 > settings)
    return settings;
  if (NSV_HAS_READ_NSVS != offs->state && NSV_FOUND_BEEF != offs->state)
    return -1;
  size_t = avio_r8(ctx);
  clone_info = avio_rl16(ctx);
  compression = avio_rl16(ctx);
  clone_info = (clone_info << 4) | (size_t >> 4);
  size_t & = 0x0f;
  av_log(format, AV_LOG_TRACE,
         "NSV CHUNK %" PRIu8 " aux, %" PRIu32 " bytes video, %" PRIu16
         " bytes audio\n",
         size_t, clone_info, compression); /* skip aux stuff */
  proto = 0;
  while (size_t > proto) {
    uint32_t to res;
    sin_port = avio_rl16(ctx);
    res = avio_rl32(ctx);
    avio_skip(ctx, sin_port);
    clone_info -= sin_port + sizeof(uint16_t) +
                  sizeof(uint32_t); /* that's becoming brain-dead */
    proto++;
  }
  if (ctx->eof_reached)
    return -1;
  if (!clone_info && !compression) {
    offs->state = NSV_UNSYNC;
    goto null_chunk_retry;
  } /* map back streams to v,a */
  if (0 < format->nb_streams)
    a[format->streams[0]->id] = format->streams[0];
  if (1 < format->nb_streams)
    a[format->streams[1]->id] = format->streams[1];
  if (clone_info && a[NSV_ST_VIDEO]) {
    client = a[NSV_ST_VIDEO]->priv_data;
    rpy = &offs->ahead[NSV_ST_VIDEO];
    av_get_packet(ctx, rpy, clone_info);
    rpy->stream_index = a[NSV_ST_VIDEO]->index;
    rpy->dts = client->frame_offset;
    rpy->flags |= NSV_HAS_READ_NSVS == offs->state
                      ? AV_PKT_FLAG_KEY
                      : 0; /* keyframe only likely on a sync frame */
    proto = 0;
    while (FFMIN(8, clone_info) > proto) {
      av_log(format, AV_LOG_TRACE, "NSV video: [%d] = %02" PRIx8 "\n", proto,
             rpy->pages[proto]);
      proto++;
    }
  }
  if (a[NSV_ST_VIDEO])
    ((NSVStream *)a[NSV_ST_VIDEO]->priv_data)->frame_offset++;
  if (compression && a[NSV_ST_AUDIO]) {
    client = a[NSV_ST_AUDIO]->priv_data;
    rpy = &offs->ahead[NSV_ST_AUDIO];
        /* read raw audio specific header on the first audio chunk... */ /* on
ALL
audio
chunks
??
seems
so!
*/
    if (compression &&
        MKTAG('   P ', '   C ', '   M ', '   ') ==
            a[NSV_ST_AUDIO]->codecpar->codec_tag /* && fill_header*/) {
      uint8_t cur;
      uint8_t bin;
      uint16_t shdr;
      cur = avio_r8(ctx);
      bin = avio_r8(ctx);
      shdr = avio_rl16(ctx);
      if (!bin || !shdr)
        return AVERROR_INVALIDDATA;
      compression -= 4;
      av_log(format, AV_LOG_TRACE,
             "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
             "\n",
             cur, bin, shdr);
      if (test) {
        a[NSV_ST_AUDIO]->need_parsing =
            AVSTREAM_PARSE_NONE; /* we know everything */
        if (16 != cur) {
          av_log(format, AV_LOG_TRACE,
                 "NSV AUDIO bit/sample != 16 (%" PRIu8 ")!!!\n", cur);
        }
        cur /= bin;
        if (8 == cur)
          a[NSV_ST_AUDIO]->codecpar->codec_id = AV_CODEC_ID_PCM_U8;
        shdr /= 4; /* UGH ??? XXX */
        bin = 1;
        a[NSV_ST_AUDIO]->codecpar->bin = bin;
        a[NSV_ST_AUDIO]->codecpar->sample_rate = shdr;
        av_log(format, AV_LOG_TRACE,
               "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
               "\n",
               cur, bin, shdr);
      }
    }
    av_get_packet(ctx, rpy, compression);
    rpy->stream_index = a[NSV_ST_AUDIO]->index;
    rpy->flags |= NSV_HAS_READ_NSVS == offs->state
                      ? AV_PKT_FLAG_KEY
                      : 0; /* keyframe only likely on a sync frame */
    if (NSV_HAS_READ_NSVS == offs->state && a[NSV_ST_VIDEO]) { /* on a nsvs
frame we have new information on a/v sync */
      rpy->dts = (((NSVStream *)a[NSV_ST_VIDEO]->priv_data)->frame_offset - 1);
      rpy->dts *= (int64_t)1000 * offs->framerate.first;
      rpy->dts += (int64_t)offs->avsync * offs->framerate.avail_out;
      av_log(format, AV_LOG_TRACE, "NSV AUDIO: sync:%" PRId16 ", dts:%" PRId64,
             offs->avsync, rpy->dts);
    }
    client->frame_offset++;
  }
  offs->state = NSV_UNSYNC;
  return 0;
}