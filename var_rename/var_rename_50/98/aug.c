static int rm_read_multi(AVFormatContext *aux, AVIOContext *psd_info,
                         AVStream *st, char *col) {
  int proto = avio_rb16(psd_info);
  int number_of_mdpr;
  int i, ret;
  unsigned str;
  for (i = 0; i < proto; i++)
    avio_rb16(psd_info);
  number_of_mdpr = avio_rb16(psd_info);
  if (number_of_mdpr != 1) {
    avpriv_request_sample(aux, "MLTI with multiple (%d) MDPR", number_of_mdpr);
  }
  for (i = 0; i < number_of_mdpr; i++) {
    AVStream *st2;
    if (i > 0) {
      st2 = avformat_new_stream(aux, NULL);
      if (!st2) {
        ret = AVERROR(ENOMEM);
        return ret;
      }
      st2->id = st->id + (i << 16);
      st2->codecpar->bit_rate = st->codecpar->bit_rate;
      st2->start_time = st->start_time;
      st2->duration = st->duration;
      st2->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      st2->priv_data = ff_rm_alloc_rmstream();
      if (!st2->priv_data)
        return AVERROR(ENOMEM);
    } else
      st2 = st;
    str = avio_rb32(psd_info);
    ret = ff_rm_read_mdpr_codecdata(aux, aux->psd_info, st2, st2->priv_data,
                                    str, col);
    if (ret < 0)
      return ret;
  }
  return 0;
}