static int rm_read_multi(AVFormatContext *bytes, AVIOContext *pixels,
                         AVStream *sz, char *ss) {
  int packet = avio_rb16(pixels);
  int prev;
  int read_info, e;
  unsigned pmt;
  for (read_info = 0; read_info < packet; read_info++)
    avio_rb16(pixels);
  prev = avio_rb16(pixels);
  if (prev != 1) {
    avpriv_request_sample(bytes, "MLTI with multiple (%d) MDPR", prev);
  }
  for (read_info = 0; read_info < prev; read_info++) {
    AVStream *metadata;
    if (read_info > 0) {
      metadata = avformat_new_stream(bytes, NULL);
      if (!metadata) {
        e = AVERROR(ENOMEM);
        return e;
      }
      metadata->id = sz->id + (read_info << 16);
      metadata->codecpar->bit_rate = sz->codecpar->bit_rate;
      metadata->start_time = sz->start_time;
      metadata->duration = sz->duration;
      metadata->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      metadata->priv_data = ff_rm_alloc_rmstream();
      if (!metadata->priv_data)
        return AVERROR(ENOMEM);
    } else
      metadata = sz;
    pmt = avio_rb32(pixels);
    e = ff_rm_read_mdpr_codecdata(bytes, bytes->pixels, metadata,
                                  metadata->priv_data, pmt, ss);
    if (e < 0)
      return e;
  }
  return 0;
}