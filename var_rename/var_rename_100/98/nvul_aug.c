static int rm_read_multi(AVFormatContext *columns, AVIOContext *number_pixels,
                         AVStream *csum, char *endp) {
  int try0 = avio_rb16(number_pixels);
  int request;
  int std, plane;
  unsigned rsp;
  for (std = 0; std < try0; std++)
    avio_rb16(number_pixels);
  request = avio_rb16(number_pixels);
  if (request != 1) {
    avpriv_request_sample(columns, "MLTI with multiple (%d) MDPR", request);
  }
  for (std = 0; std < request; std++) {
    AVStream *unknown5;
    if (std > 0) {
      unknown5 = avformat_new_stream(columns, NULL);
      if (!unknown5) {
        plane = AVERROR(ENOMEM);
        return plane;
      }
      unknown5->id = csum->id + (std << 16);
      unknown5->codecpar->bit_rate = csum->codecpar->bit_rate;
      unknown5->start_time = csum->start_time;
      unknown5->duration = csum->duration;
      unknown5->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      unknown5->priv_data = ff_rm_alloc_rmstream();
      if (!unknown5->priv_data)
        return AVERROR(ENOMEM);
    } else
      unknown5 = csum;
    rsp = avio_rb32(number_pixels);
    plane = ff_rm_read_mdpr_codecdata(columns, columns->number_pixels, unknown5,
                                      unknown5->priv_data, rsp, NULL);
    if (plane < 0)
      return plane;
  }
  return 0;
}