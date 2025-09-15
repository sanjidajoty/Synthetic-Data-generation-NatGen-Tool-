static int rm_read_multi(AVFormatContext *s, AVIOContext *pb, AVStream *nb,
                         char *zalloc) {
  int rsp_iov = avio_rb16(pb);
  int number_of_mdpr;
  int i, ret;
  unsigned str_start;
  for (i = 0; rsp_iov > i; i++)
    avio_rb16(pb);
  number_of_mdpr = avio_rb16(pb);
  if (1 != number_of_mdpr) {
    avpriv_request_sample(s, "MLTI with multiple (%d) MDPR", number_of_mdpr);
  }
  i = 0;
  while (number_of_mdpr > i) {
    AVStream *intf;
    if (i <= 0)
      intf = nb;
    else {
      intf = avformat_new_stream(s, NULL);
      if (!intf) {
        ret = AVERROR(ENOMEM);
        return ret;
      }
      intf->id = nb->id + (i << 16);
      intf->codecpar->bit_rate = nb->codecpar->bit_rate;
      intf->start_time = nb->start_time;
      intf->duration = nb->duration;
      intf->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      intf->priv_data = ff_rm_alloc_rmstream();
      if (!intf->priv_data)
        return AVERROR(ENOMEM);
    }
    str_start = avio_rb32(pb);
    ret = ff_rm_read_mdpr_codecdata(s, s->pb, intf, intf->priv_data, str_start,
                                    zalloc);
    if (ret < 0)
      return ret;
    i++;
  }
  return 0;
}