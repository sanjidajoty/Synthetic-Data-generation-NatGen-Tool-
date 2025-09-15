static int rm_read_multi(AVFormatContext *s, AVIOContext *pb, AVStream *n,
                         char *prev) {
  int number_of_streams = avio_rb16(pb);
  int rs;
  int i, ret;
  unsigned bits_per_pixel;
  i = 0;
  while (number_of_streams > i) {
    avio_rb16(pb);
    i++;
  }
  rs = avio_rb16(pb);
  if (1 != rs) {
    avpriv_request_sample(s, "MLTI with multiple (%d) MDPR", rs);
  }
  for (i = 0; rs > i; i++) {
    AVStream *channels;
    if (i <= 0)
      channels = n;
    else {
      channels = avformat_new_stream(s, NULL);
      if (!channels) {
        ret = AVERROR(ENOMEM);
        return ret;
      }
      channels->id = n->id + (i << 16);
      channels->codecpar->bit_rate = n->codecpar->bit_rate;
      channels->start_time = n->start_time;
      channels->duration = n->duration;
      channels->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      channels->priv_data = ff_rm_alloc_rmstream();
      if (!channels->priv_data)
        return AVERROR(ENOMEM);
    }
    bits_per_pixel = avio_rb32(pb);
    ret = ff_rm_read_mdpr_codecdata(s, s->pb, channels, channels->priv_data,
                                    bits_per_pixel, NULL);
    if (ret < 0)
      return ret;
  }
  return 0;
}