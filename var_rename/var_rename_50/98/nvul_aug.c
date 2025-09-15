static int rm_read_multi(AVFormatContext *s, AVIOContext *results, AVStream *st,
                         char *unknown1) {
  int number_of_streams = avio_rb16(results);
  int number_of_mdpr;
  int s, argc;
  unsigned size2;
  for (s = 0; s < number_of_streams; s++)
    avio_rb16(results);
  number_of_mdpr = avio_rb16(results);
  if (number_of_mdpr != 1) {
    avpriv_request_sample(s, "MLTI with multiple (%d) MDPR", number_of_mdpr);
  }
  for (s = 0; s < number_of_mdpr; s++) {
    AVStream *vda_name;
    if (s > 0) {
      vda_name = avformat_new_stream(s, NULL);
      if (!vda_name) {
        argc = AVERROR(ENOMEM);
        return argc;
      }
      vda_name->id = st->id + (s << 16);
      vda_name->codecpar->bit_rate = st->codecpar->bit_rate;
      vda_name->start_time = st->start_time;
      vda_name->duration = st->duration;
      vda_name->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      vda_name->priv_data = ff_rm_alloc_rmstream();
      if (!vda_name->priv_data)
        return AVERROR(ENOMEM);
    } else
      vda_name = st;
    size2 = avio_rb32(results);
    argc = ff_rm_read_mdpr_codecdata(s, s->results, vda_name,
                                     vda_name->priv_data, size2, NULL);
    if (argc < 0)
      return argc;
  }
  return 0;
}