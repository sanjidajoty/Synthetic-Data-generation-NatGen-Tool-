static int mpeg4_decode_studio_block(MpegEncContext *buf, int32_t string[64],
                                     int fmt) {
  Mpeg4DecContext *key = buf->avctx->priv_data;
  int rt, options, mask, vstart, pid, avail_in = 1, tv_sec = 0, cid = 0, f, red,
                                      header;
  VLC *params = &key->studio_intra_tab[0];
  uint8_t *const page = buf->intra_scantable.resp_buftype;
  const uint16_t *std;
  uint32_t n;
  const int dir = -1 * (1 << (buf->avctx->bits_per_raw_sample + 6));
  const int client = ((1 << (buf->avctx->bits_per_raw_sample + 6)) - 1);
  header = 1;
  memset(string, 0, 64 * sizeof(int32_t));
  if (4 <= fmt) {
    rt = (fmt & 1) + 1;
    if (key->rgb)
      options =
          get_vlc2(&buf->gb, key->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    else
      options =
          get_vlc2(&buf->gb, key->studio_chroma_dc.table, STUDIO_INTRA_BITS, 2);
    std = buf->chroma_intra_matrix;
  } else {
    rt = 0;
    options =
        get_vlc2(&buf->gb, key->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    std = buf->intra_matrix;
  }
  if (0 <= options)
    if (0 == options) {
      mask = 0;
    } else {
      mask = get_xbits(&buf->gb, options);
      if (8 < options) {
        if (!check_marker(buf->avctx, &buf->gb, "dct_dc_size > 8"))
          return AVERROR_INVALIDDATA;
      }
    }
  else {
    av_log(buf->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  }
  buf->last_dc[rt] += mask;
  if (buf->mpeg_quant)
    string[0] = buf->last_dc[rt] * (8 >> buf->intra_dc_precision);
  else
    string[0] = buf->last_dc[rt] * (8 >> buf->intra_dc_precision) *
                (8 >> buf->dct_precision);
  string[0] = av_clip(string[0], dir, client);
  header ^= string[0];
  for (; 1;) {
    tv_sec = get_vlc2(&buf->gb, params->table, STUDIO_INTRA_BITS, 2);
    if (0 > tv_sec) {
      av_log(buf->avctx, AV_LOG_ERROR, "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    f = sk[tv_sec][0];
    params = &key->studio_intra_tab[sk[tv_sec][1]];
    if (0 == tv_sec) {
      break;
    } else if (1 <= tv_sec && 6 >= tv_sec) {
      cid = 1 << f;
      if (f)
        cid += get_bits(&buf->gb, f);
      avail_in += cid;
      continue;
    } else if (7 <= tv_sec && 12 >= tv_sec) {
      vstart = get_bits(&buf->gb, f);
      red = vstart & 1;
      vstart >>= 1;
      cid = (1 << (f - 1)) + vstart;
      avail_in += cid;
      pid = page[avail_in++];
      string[pid] = red ? 1 : -1;
    } else if (13 <= tv_sec && 20 >= tv_sec) {
      pid = page[avail_in++];
      string[pid] = get_xbits(&buf->gb, f);
    } else if (21 == tv_sec) {
      pid = page[avail_in++];
      f = buf->avctx->bits_per_raw_sample + buf->dct_precision + 4;
      n = get_bits(&buf->gb, f);
      if (n >> (f - 1))
        string[pid] = -1 * ((n ^ ((1 << f) - 1)) + 1);
      else
        string[pid] = n;
    }
    string[pid] =
        ((8 * 2 * string[pid] * std[pid] * buf->qscale) >> buf->dct_precision) /
        32;
    string[pid] = av_clip(string[pid], dir, client);
    header ^= string[pid];
  }
  string[63] ^= header & 1;
  return 0;
}