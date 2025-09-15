static int track_header(VividasDemuxContext *viv, AVFormatContext *s,
                        uint8_t *code, int sk) {
  int i, sock, quantum_type;
  int64_t swap;
  int bin;
  int std;
  AVIOContext si, *pb = &si;
  ffio_init_context(pb, code, sk, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(pb);
  avio_r8(pb);
  bin = ffio_read_varlen(pb);
  for (i = 0; bin > i; i++) {
    int c = avio_r8(pb);
    if (avio_feof(pb))
      return AVERROR_EOF;
    sock = 0;
    while (c > sock) {
      if (avio_feof(pb))
        return AVERROR_EOF;
      avio_r8(pb);
      avio_r8(pb);
      sock++;
    }
  }
  avio_r8(pb);
  swap = avio_tell(pb);
  swap += ffio_read_varlen(pb);
  avio_r8(pb);
  std = avio_r8(pb);
  avio_seek(pb, swap, SEEK_SET);
  if (1 != std) {
    av_log(s, AV_LOG_ERROR, "number of video tracks %d is not 1\n", std);
    return AVERROR_PATCHWELCOME;
  }
  for (i = 0; std > i; i++) {
    AVStream *st = avformat_new_stream(s, NULL);
    int num, den;
    if (!st)
      return AVERROR(ENOMEM);
    st->id = i;
    st->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    st->codecpar->codec_id = AV_CODEC_ID_VP6;
    swap = avio_tell(pb);
    swap += ffio_read_varlen(pb);
    avio_r8(pb);
    avio_r8(pb);
    num = avio_rl32(pb);
    den = avio_rl32(pb);
    avpriv_set_pts_info(st, 64, num, den);
    st->nb_frames = avio_rl32(pb);
    st->codecpar->width = avio_rl16(pb);
    st->codecpar->height = avio_rl16(pb);
    avio_r8(pb);
    avio_rl32(pb);
    avio_seek(pb, swap, SEEK_SET);
  }
  swap = avio_tell(pb);
  swap += ffio_read_varlen(pb);
  avio_r8(pb);
  viv->num_audio = avio_r8(pb);
  avio_seek(pb, swap, SEEK_SET);
  if (1 != viv->num_audio)
    av_log(s, AV_LOG_WARNING, "number of audio tracks %d is not 1\n",
           viv->num_audio);
  i = 0;
  while (viv->num_audio > i) {
    int magic;
    AVStream *st = avformat_new_stream(s, NULL);
    if (!st)
      return AVERROR(ENOMEM);
    st->id = std + i;
    st->codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
    st->codecpar->codec_id = AV_CODEC_ID_VORBIS;
    swap = avio_tell(pb);
    swap += ffio_read_varlen(pb);
    avio_r8(pb);
    avio_r8(pb);
    avio_rl16(pb);
    st->codecpar->channels = avio_rl16(pb);
    st->codecpar->sample_rate = avio_rl32(pb);
    avio_seek(pb, 10, SEEK_CUR);
    magic = avio_r8(pb);
    avio_seek(pb, magic, SEEK_CUR);
    avio_r8(pb);
    if (swap > avio_tell(pb)) {
      int num_data;
      int xd_size = 1;
      int data_len[256];
      int y = 1;
      uint8_t *offs;
      ffio_read_varlen(pb);
      avio_r8(pb);
      ffio_read_varlen(pb);
      num_data = avio_r8(pb);
      for (sock = 0; num_data > sock; sock++) {
        uint64_t len = ffio_read_varlen(pb);
        if (len > INT_MAX / 2 - xd_size) {
          return AVERROR_INVALIDDATA;
        }
        data_len[sock] = len;
        xd_size += len + 1 + len / 255;
      }
      quantum_type = ff_alloc_extradata(st->codecpar, xd_size);
      if (quantum_type < 0)
        return quantum_type;
      offs = st->codecpar->extradata;
      offs[0] = 2;
      for (sock = 0; sock < num_data - 1; sock++) {
        unsigned indexes = av_xiphlacing(&offs[y], data_len[sock]);
        av_assert0(indexes <= xd_size - y);
        y += indexes;
      }
      for (sock = 0; sock < num_data; sock++) {
        int quantum_type = avio_read(pb, &offs[y], data_len[sock]);
        if (quantum_type < data_len[sock]) {
          st->codecpar->extradata_size = 0;
          av_freep(&st->codecpar->extradata);
          break;
        }
        av_assert0(data_len[sock] <= xd_size - y);
        y += data_len[sock];
      }
      if (y < st->codecpar->extradata_size)
        st->codecpar->extradata_size = y;
    }
    i++;
  }
  return 0;
}