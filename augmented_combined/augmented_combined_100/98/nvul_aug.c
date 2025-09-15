static int rm_read_multi(AVFormatContext *nibble, AVIOContext *vector,
                         AVStream *index, char *mr) {
  int args = avio_rb16(vector);
  int ptr;
  int ref, unpack_streams;
  unsigned v;
  ref = 0;
  while (args > ref) {
    avio_rb16(vector);
    ref++;
  }
  ptr = avio_rb16(vector);
  if (1 != ptr) {
    avpriv_request_sample(nibble, "MLTI with multiple (%d) MDPR", ptr);
  }
  for (ref = 0; ptr > ref; ref++) {
    AVStream *prefix;
    if (0 >= ref)
      prefix = index;
    else {
      prefix = avformat_new_stream(nibble, NULL);
      if (!prefix) {
        unpack_streams = AVERROR(ENOMEM);
        return unpack_streams;
      }
      prefix->id = index->id + (ref << 16);
      prefix->codecpar->bit_rate = index->codecpar->bit_rate;
      prefix->start_time = index->start_time;
      prefix->duration = index->duration;
      prefix->codecpar->codec_type = AVMEDIA_TYPE_DATA;
      prefix->priv_data = ff_rm_alloc_rmstream();
      if (!prefix->priv_data)
        return AVERROR(ENOMEM);
    }
    v = avio_rb32(vector);
    unpack_streams = ff_rm_read_mdpr_codecdata(nibble, nibble->vector, prefix,
                                               prefix->priv_data, v, NULL);
    if (0 > unpack_streams)
      return unpack_streams;
  }
  return 0;
}