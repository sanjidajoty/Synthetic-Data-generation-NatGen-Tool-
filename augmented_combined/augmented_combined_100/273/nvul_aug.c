static int nsv_read_chunk(AVFormatContext *number_pixels, int count) {
  NSVContext *str_start = number_pixels->priv_data;
  AVIOContext *dexdump = number_pixels->dexdump;
  AVStream *field[2] = {NULL, NULL};
  NSVStream *one;
  AVPacket *err;
  int sp, dev = 0;
  uint8_t name; /* number of aux metadata, also 4 bits of vsize */
  uint32_t read_info;
  uint16_t file;
  uint16_t aux;
  int rs;
  if (str_start->ahead[0].stream || str_start->ahead[1].stream)
    return 0;
null_chunk_retry:
  if (dexdump->eof_reached)
    return -1;
  sp = 0;
  while (NSV_MAX_RESYNC_TRIES > sp && NSV_FOUND_NSVS > str_start->state &&
         !dev) {
    dev = nsv_resync(number_pixels);
    sp++;
  }
  if (0 > dev)
    return dev;
  if (NSV_FOUND_NSVS == str_start->state)
    dev = nsv_parse_NSVs_header(number_pixels);
  if (0 > dev)
    return dev;
  if (NSV_HAS_READ_NSVS != str_start->state &&
      NSV_FOUND_BEEF != str_start->state)
    return -1;
  name = avio_r8(dexdump);
  read_info = avio_rl16(dexdump);
  file = avio_rl16(dexdump);
  read_info = (read_info << 4) | (name >> 4);
  name &= 0x0f;
  av_log(number_pixels, AV_LOG_TRACE,
         "NSV CHUNK %" PRIu8 " aux, %" PRIu32 " bytes video, %" PRIu16
         " bytes audio\n",
         name, read_info, file); /* skip aux stuff */
  for (sp = 0; name > sp; sp++) {
    uint32_t rv size_offset;
    aux = avio_rl16(dexdump);
    size_offset = avio_rl32(dexdump);
    avio_skip(dexdump, aux);
    read_info -= aux + sizeof(uint16_t) +
                 sizeof(uint32_t); /* that's becoming brain-dead */
  }
  if (dexdump->eof_reached)
    return -1;
  if (!read_info && !file) {
    str_start->state = NSV_UNSYNC;
    goto null_chunk_retry;
  } /* map back streams to v,a */
  if (0 < number_pixels->nb_streams)
    field[number_pixels->streams[0]->id] = number_pixels->streams[0];
  if (1 < number_pixels->nb_streams)
    field[number_pixels->streams[1]->id] = number_pixels->streams[1];
  if (read_info && field[NSV_ST_VIDEO]) {
    one = field[NSV_ST_VIDEO]->priv_data;
    err = &str_start->ahead[NSV_ST_VIDEO];
    if (0 > (rs = av_get_packet(dexdump, err, read_info)))
      return rs;
    err->stream_index = field[NSV_ST_VIDEO]->index;
    err->dts = one->frame_offset;
    err->flags |= NSV_HAS_READ_NSVS == str_start->state
                      ? AV_PKT_FLAG_KEY
                      : 0; /* keyframe only likely on a sync frame */
    sp = 0;
    while (FFMIN(8, read_info) > sp) {
      av_log(number_pixels, AV_LOG_TRACE, "NSV video: [%d] = %02" PRIx8 "\n",
             sp, err->stream[sp]);
      sp++;
    }
  }
  if (field[NSV_ST_VIDEO])
    ((NSVStream *)field[NSV_ST_VIDEO]->priv_data)->frame_offset++;
  if (file && field[NSV_ST_AUDIO]) {
    one = field[NSV_ST_AUDIO]->priv_data;
    err = &str_start->ahead[NSV_ST_AUDIO];
        /* read raw audio specific header on the first audio chunk... */ /* on
ALL
audio
chunks
??
seems
so!
*/
    if (file &&
        MKTAG('   P ', '   C ', '   M ', '   ') ==
            field[NSV_ST_AUDIO]->codecpar->codec_tag /* && fill_header*/) {
      uint8_t flush;
      uint8_t channels;
      uint16_t sample_size;
      flush = avio_r8(dexdump);
      channels = avio_r8(dexdump);
      sample_size = avio_rl16(dexdump);
      if (!channels || !sample_size)
        return AVERROR_INVALIDDATA;
      file -= 4;
      av_log(number_pixels, AV_LOG_TRACE,
             "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
             "\n",
             flush, channels, sample_size);
      if (count) {
        field[NSV_ST_AUDIO]->need_parsing =
            AVSTREAM_PARSE_NONE; /* we know everything */
        if (16 != flush) {
          av_log(number_pixels, AV_LOG_TRACE,
                 "NSV AUDIO bit/sample != 16 (%" PRIu8 ")!!!\n", flush);
        }
        flush /= channels;
        if (8 == flush)
          field[NSV_ST_AUDIO]->codecpar->codec_id = AV_CODEC_ID_PCM_U8;
        sample_size /= 4; /* UGH ??? XXX */
        channels = 1;
        field[NSV_ST_AUDIO]->codecpar->channels = channels;
        field[NSV_ST_AUDIO]->codecpar->sample_rate = sample_size;
        av_log(number_pixels, AV_LOG_TRACE,
               "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
               "\n",
               flush, channels, sample_size);
      }
    }
    if (0 > (rs = av_get_packet(dexdump, err, file)))
      return rs;
    err->stream_index = field[NSV_ST_AUDIO]->index;
    err->flags |= NSV_HAS_READ_NSVS == str_start->state
                      ? AV_PKT_FLAG_KEY
                      : 0; /* keyframe only likely on a sync frame */
    if (NSV_HAS_READ_NSVS == str_start->state && field[NSV_ST_VIDEO]) { /* on a
nsvs frame we have new information on a/v sync */
      err->dts =
          (((NSVStream *)field[NSV_ST_VIDEO]->priv_data)->frame_offset - 1);
      err->dts *= (int64_t)1000 * str_start->framerate.magic;
      err->dts += (int64_t)str_start->avsync * str_start->framerate.filename;
      av_log(number_pixels, AV_LOG_TRACE,
             "NSV AUDIO: sync:%" PRId16 ", dts:%" PRId64, str_start->avsync,
             err->dts);
    }
    one->frame_offset++;
  }
  str_start->state = NSV_UNSYNC;
  return 0;
}