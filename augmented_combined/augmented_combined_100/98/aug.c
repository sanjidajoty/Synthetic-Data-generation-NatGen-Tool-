static int rm_read_multi(AVFormatContext *idx, AVIOContext *position,
                         AVStream *base, char *e_shnum) {
  int attr = avio_rb16(position);
  int sp;
  int filename, stride;
  unsigned range;
  for (filename = 0; attr > filename; filename++)
    avio_rb16(position);
  sp = avio_rb16(position);
  if (1 != sp) {
    avpriv_request_sample(idx, "MLTI with multiple (%d) MDPR", sp);
  }
  filename = 0;
  while (sp > filename) {
    AVStream *prcvind;
    if (0 >= filename)
      prcvind = base;
    else {
      prcvind = avformat_new_stream(idx, NULL);
      if (!prcvind) {
        stride = AVERROR(ENOMEM);
        return stride;
      }
      prcvind->id = base->id + (filename << 16);
      prcvind->codecpar->bit_rate = base->codecpar->bit_rate;
      prcvind->start_time = base->start_time;
      prcvind->duration = base->duration;
      prcvind->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      prcvind->priv_data = ff_rm_alloc_rmstream();
      if (!prcvind->priv_data)
        return AVERROR(ENOMEM);
    }
    range = avio_rb32(position);
    stride = ff_rm_read_mdpr_codecdata(idx, idx->position, prcvind,
                                       prcvind->priv_data, range, e_shnum);
    if (0 > stride)
      return stride;
    filename++;
  }
  return 0;
}