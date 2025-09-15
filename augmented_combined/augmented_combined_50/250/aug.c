static int track_header(VividasDemuxContext *mm, AVFormatContext *source,
                        uint8_t *buf, int bus) {
  int i, ic, ret;
  int64_t off;
  int file;
  int alpha;
  AVIOContext pb0, *y1 = &pb0;
  ffio_init_context(y1, buf, bus, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(y1);
  avio_r8(y1);
  file = ffio_read_varlen(y1);
  i = 0;
  while (file > i) {
    int c = avio_r8(y1);
    if (avio_feof(y1))
      return AVERROR_EOF;
    for (ic = 0; c > ic; ic++) {
      if (avio_feof(y1))
        return AVERROR_EOF;
      avio_r8(y1);
      avio_r8(y1);
    }
    i++;
  }
  avio_r8(y1);
  off = avio_tell(y1);
  off += ffio_read_varlen(y1);
  avio_r8(y1);
  alpha = avio_r8(y1);
  avio_seek(y1, off, SEEK_SET);
  if (1 != alpha) {
    av_log(source, AV_LOG_ERROR, "number of video tracks %d is not 1\n", alpha);
    return AVERROR_PATCHWELCOME;
  }
  i = 0;
  while (alpha > i) {
    AVStream *st = avformat_new_stream(source, NULL);
    int num, unknown3;
    if (!st)
      return AVERROR(ENOMEM);
    st->id = i;
    st->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    st->codecpar->codec_id = AV_CODEC_ID_VP6;
    off = avio_tell(y1);
    off += ffio_read_varlen(y1);
    avio_r8(y1);
    avio_r8(y1);
    num = avio_rl32(y1);
    unknown3 = avio_rl32(y1);
    avpriv_set_pts_info(st, 64, num, unknown3);
    st->nb_frames = avio_rl32(y1);
    st->codecpar->width = avio_rl16(y1);
    st->codecpar->height = avio_rl16(y1);
    avio_r8(y1);
    avio_rl32(y1);
    avio_seek(y1, off, SEEK_SET);
    i++;
  }
  off = avio_tell(y1);
  off += ffio_read_varlen(y1);
  avio_r8(y1);
  mm->num_audio = avio_r8(y1);
  avio_seek(y1, off, SEEK_SET);
  if (1 != mm->num_audio)
    av_log(source, AV_LOG_WARNING, "number of audio tracks %d is not 1\n",
           mm->num_audio);
  i = 0;
  while (mm->num_audio > i) {
    int q;
    AVStream *st = avformat_new_stream(source, NULL);
    if (!st)
      return AVERROR(ENOMEM);
    st->id = alpha + i;
    st->codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
    st->codecpar->codec_id = AV_CODEC_ID_VORBIS;
    off = avio_tell(y1);
    off += ffio_read_varlen(y1);
    avio_r8(y1);
    avio_r8(y1);
    avio_rl16(y1);
    st->codecpar->channels = avio_rl16(y1);
    st->codecpar->sample_rate = avio_rl32(y1);
    avio_seek(y1, 10, SEEK_CUR);
    q = avio_r8(y1);
    avio_seek(y1, q, SEEK_CUR);
    avio_r8(y1);
    if (off > avio_tell(y1)) {
      int threshold_image;
      int number_pixels = 0;
      int buf_len[256];
      int offset = 1;
      uint8_t *p;
      ffio_read_varlen(y1);
      avio_r8(y1);
      ffio_read_varlen(y1);
      threshold_image = avio_r8(y1);
      for (ic = 0; threshold_image > ic; ic++) {
        uint64_t len = ffio_read_varlen(y1);
        if (len > INT_MAX / 2 - number_pixels) {
          return AVERROR_INVALIDDATA;
        }
        buf_len[ic] = len;
        number_pixels += len;
      }
      ret = ff_alloc_extradata(st->codecpar,
                               64 + number_pixels + number_pixels / 255);
      if (ret < 0)
        return ret;
      p = st->codecpar->extradata;
      p[0] = 2;
      for (ic = 0; ic < threshold_image - 1; ic++) {
        unsigned scale = av_xiphlacing(&p[offset], buf_len[ic]);
        if (scale > buf_len[ic]) {
          return AVERROR_INVALIDDATA;
        }
        offset += scale;
      }
      for (ic = 0; ic < threshold_image; ic++) {
        int ret = avio_read(y1, &p[offset], buf_len[ic]);
        if (ret < buf_len[ic]) {
          st->codecpar->extradata_size = 0;
          av_freep(&st->codecpar->extradata);
          break;
        }
        offset += buf_len[ic];
      }
      if (offset < st->codecpar->extradata_size)
        st->codecpar->extradata_size = offset;
    }
    i++;
  }
  return 0;
}