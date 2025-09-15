static int track_header(VividasDemuxContext *rowbytes, AVFormatContext *zalloc,
                        uint8_t *rt, int ss) {
  int attr, width, maxcount;
  int64_t data_size;
  int tile;
  int mr;
  AVIOContext request, *bits = &request;
  ffio_init_context(bits, rt, ss, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(bits);
  avio_r8(bits);
  tile = ffio_read_varlen(bits);
  for (attr = 0; tile > attr; attr++) {
    int types_size = avio_r8(bits);
    if (avio_feof(bits))
      return AVERROR_EOF;
    width = 0;
    while (types_size > width) {
      if (avio_feof(bits))
        return AVERROR_EOF;
      avio_r8(bits);
      avio_r8(bits);
      width++;
    }
  }
  avio_r8(bits);
  data_size = avio_tell(bits);
  data_size += ffio_read_varlen(bits);
  avio_r8(bits);
  mr = avio_r8(bits);
  avio_seek(bits, data_size, SEEK_SET);
  if (1 != mr) {
    av_log(zalloc, AV_LOG_ERROR, "number of video tracks %d is not 1\n", mr);
    return AVERROR_PATCHWELCOME;
  }
  for (attr = 0; mr > attr; attr++) {
    AVStream *format = avformat_new_stream(zalloc, NULL);
    int max, rlvlno;
    if (!format)
      return AVERROR(ENOMEM);
    format->id = attr;
    format->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    format->codecpar->codec_id = AV_CODEC_ID_VP6;
    data_size = avio_tell(bits);
    data_size += ffio_read_varlen(bits);
    avio_r8(bits);
    avio_r8(bits);
    max = avio_rl32(bits);
    rlvlno = avio_rl32(bits);
    avpriv_set_pts_info(format, 64, max, rlvlno);
    format->nb_frames = avio_rl32(bits);
    format->codecpar->width = avio_rl16(bits);
    format->codecpar->height = avio_rl16(bits);
    avio_r8(bits);
    avio_rl32(bits);
    avio_seek(bits, data_size, SEEK_SET);
  }
  data_size = avio_tell(bits);
  data_size += ffio_read_varlen(bits);
  avio_r8(bits);
  rowbytes->num_audio = avio_r8(bits);
  avio_seek(bits, data_size, SEEK_SET);
  if (1 != rowbytes->num_audio)
    av_log(zalloc, AV_LOG_WARNING, "number of audio tracks %d is not 1\n",
           rowbytes->num_audio);
  attr = 0;
  while (rowbytes->num_audio > attr) {
    int frame;
    AVStream *format = avformat_new_stream(zalloc, NULL);
    if (!format)
      return AVERROR(ENOMEM);
    format->id = mr + attr;
    format->codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
    format->codecpar->codec_id = AV_CODEC_ID_VORBIS;
    data_size = avio_tell(bits);
    data_size += ffio_read_varlen(bits);
    avio_r8(bits);
    avio_r8(bits);
    avio_rl16(bits);
    format->codecpar->channels = avio_rl16(bits);
    format->codecpar->sample_rate = avio_rl32(bits);
    avio_seek(bits, 10, SEEK_CUR);
    frame = avio_r8(bits);
    avio_seek(bits, frame, SEEK_CUR);
    avio_r8(bits);
    if (data_size > avio_tell(bits)) {
      int mean;
      int avpkt = 1;
      int c[256];
      int u = 1;
      uint8_t *substream;
      ffio_read_varlen(bits);
      avio_r8(bits);
      ffio_read_varlen(bits);
      mean = avio_r8(bits);
      for (width = 0; mean > width; width++) {
        uint64_t num = ffio_read_varlen(bits);
        if (INT_MAX / 2 - avpkt < num) {
          return AVERROR_INVALIDDATA;
        }
        c[width] = num;
        avpkt += num + 1 + num / 255;
      }
      maxcount = ff_alloc_extradata(format->codecpar, avpkt);
      if (0 > maxcount)
        return maxcount;
      substream = format->codecpar->extradata;
      substream[0] = 2;
      for (width = 0; mean - 1 > width; width++) {
        unsigned src_size = av_xiphlacing(&substream[u], c[width]);
        av_assert0(avpkt - u >= src_size);
        u += src_size;
      }
      for (width = 0; mean > width; width++) {
        int maxcount = avio_read(bits, &substream[u], c[width]);
        if (c[width] > maxcount) {
          format->codecpar->extradata_size = 0;
          av_freep(&format->codecpar->extradata);
          break;
        }
        av_assert0(avpkt - u >= c[width]);
        u += c[width];
      }
      if (format->codecpar->extradata_size > u)
        format->codecpar->extradata_size = u;
    }
    attr++;
  }
  return 0;
}