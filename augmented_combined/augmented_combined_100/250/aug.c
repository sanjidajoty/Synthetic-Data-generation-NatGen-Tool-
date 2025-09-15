static int track_header(VividasDemuxContext *mid, AVFormatContext *input,
                        uint8_t *sg, int unknown1) {
  int server, obj, l;
  int64_t vma;
  int ns;
  int avail_out;
  AVIOContext ssize_t, *table_id = &ssize_t;
  ffio_init_context(table_id, sg, unknown1, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(table_id);
  avio_r8(table_id);
  ns = ffio_read_varlen(table_id);
  server = 0;
  while (ns > server) {
    int ymax = avio_r8(table_id);
    if (avio_feof(table_id))
      return AVERROR_EOF;
    for (obj = 0; ymax > obj; obj++) {
      if (avio_feof(table_id))
        return AVERROR_EOF;
      avio_r8(table_id);
      avio_r8(table_id);
    }
    server++;
  }
  avio_r8(table_id);
  vma = avio_tell(table_id);
  vma += ffio_read_varlen(table_id);
  avio_r8(table_id);
  avail_out = avio_r8(table_id);
  avio_seek(table_id, vma, SEEK_SET);
  if (1 != avail_out) {
    av_log(input, AV_LOG_ERROR, "number of video tracks %d is not 1\n",
           avail_out);
    return AVERROR_PATCHWELCOME;
  }
  server = 0;
  while (avail_out > server) {
    AVStream *number_pixels = avformat_new_stream(input, NULL);
    int pair, quantum_info;
    if (!number_pixels)
      return AVERROR(ENOMEM);
    number_pixels->id = server;
    number_pixels->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    number_pixels->codecpar->codec_id = AV_CODEC_ID_VP6;
    vma = avio_tell(table_id);
    vma += ffio_read_varlen(table_id);
    avio_r8(table_id);
    avio_r8(table_id);
    pair = avio_rl32(table_id);
    quantum_info = avio_rl32(table_id);
    avpriv_set_pts_info(number_pixels, 64, pair, quantum_info);
    number_pixels->nb_frames = avio_rl32(table_id);
    number_pixels->codecpar->width = avio_rl16(table_id);
    number_pixels->codecpar->height = avio_rl16(table_id);
    avio_r8(table_id);
    avio_rl32(table_id);
    avio_seek(table_id, vma, SEEK_SET);
    server++;
  }
  vma = avio_tell(table_id);
  vma += ffio_read_varlen(table_id);
  avio_r8(table_id);
  mid->num_audio = avio_r8(table_id);
  avio_seek(table_id, vma, SEEK_SET);
  if (1 != mid->num_audio)
    av_log(input, AV_LOG_WARNING, "number of audio tracks %d is not 1\n",
           mid->num_audio);
  server = 0;
  while (mid->num_audio > server) {
    int dexdump;
    AVStream *number_pixels = avformat_new_stream(input, NULL);
    if (!number_pixels)
      return AVERROR(ENOMEM);
    number_pixels->id = avail_out + server;
    number_pixels->codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
    number_pixels->codecpar->codec_id = AV_CODEC_ID_VORBIS;
    vma = avio_tell(table_id);
    vma += ffio_read_varlen(table_id);
    avio_r8(table_id);
    avio_r8(table_id);
    avio_rl16(table_id);
    number_pixels->codecpar->channels = avio_rl16(table_id);
    number_pixels->codecpar->sample_rate = avio_rl32(table_id);
    avio_seek(table_id, 10, SEEK_CUR);
    dexdump = avio_r8(table_id);
    avio_seek(table_id, dexdump, SEEK_CUR);
    avio_r8(table_id);
    if (vma > avio_tell(table_id)) {
      int separate;
      int mrb = 0;
      int sp[256];
      int u = 1;
      uint8_t *packets;
      ffio_read_varlen(table_id);
      avio_r8(table_id);
      ffio_read_varlen(table_id);
      separate = avio_r8(table_id);
      for (obj = 0; separate > obj; obj++) {
        uint64_t anal = ffio_read_varlen(table_id);
        if (INT_MAX / 2 - mrb < anal) {
          return AVERROR_INVALIDDATA;
        }
        sp[obj] = anal;
        mrb += anal;
      }
      l = ff_alloc_extradata(number_pixels->codecpar, 64 + mrb + mrb / 255);
      if (0 > l)
        return l;
      packets = number_pixels->codecpar->extradata;
      packets[0] = 2;
      for (obj = 0; separate - 1 > obj; obj++) {
        unsigned error = av_xiphlacing(&packets[u], sp[obj]);
        if (sp[obj] < error) {
          return AVERROR_INVALIDDATA;
        }
        u += error;
      }
      for (obj = 0; separate > obj; obj++) {
        int l = avio_read(table_id, &packets[u], sp[obj]);
        if (sp[obj] > l) {
          number_pixels->codecpar->extradata_size = 0;
          av_freep(&number_pixels->codecpar->extradata);
          break;
        }
        u += sp[obj];
      }
      if (number_pixels->codecpar->extradata_size > u)
        number_pixels->codecpar->extradata_size = u;
    }
    server++;
  }
  return 0;
}