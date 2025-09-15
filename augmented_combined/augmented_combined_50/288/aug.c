static int decode_frame(AVCodecContext *avctx, void *level, int *got_frame,
                        AVPacket *avpkt) {
  EXRContext *vda_next = avctx->priv_data;
  ThreadFrame si = {.f = level};
  AVFrame *sc = level;
  uint8_t *cur;
  int resno, param, ret, ymax;
  int planes;
  int out_line_size;
  int client;
  uint64_t indexes;
  uint64_t start_next_scanline;
  PutByteContext offs;
  bytestream2_init(&vda_next->gb, avpkt->level, avpkt->size);
  if (0 > (ret = decode_header(vda_next, sc)))
    return ret;
  switch (vda_next->pixel_type) {
  case EXR_FLOAT:
  case EXR_HALF:
    if (vda_next->channel_offsets[3] < 0) {
      if (!vda_next->is_luma) {
        avctx->pix_fmt = AV_PIX_FMT_GBRPF32;
      } else {
        avctx->pix_fmt = AV_PIX_FMT_GRAYF32;
      }
    } else {
      if (!vda_next->is_luma) {
        avctx->pix_fmt = AV_PIX_FMT_GBRAPF32;
      } else {
        avctx->pix_fmt = AV_PIX_FMT_GBRAPF32;
      }
    }
    break;
  case EXR_UINT:
    if (vda_next->channel_offsets[3] >= 0) {
      if (!vda_next->is_luma) {
        avctx->pix_fmt = AV_PIX_FMT_RGBA64;
      } else {
        avctx->pix_fmt = AV_PIX_FMT_YA16;
      }
    } else {
      if (!vda_next->is_luma) {
        avctx->pix_fmt = AV_PIX_FMT_RGB48;
      } else {
        avctx->pix_fmt = AV_PIX_FMT_GRAY16;
      }
    }
    break;
  default:
    av_log(avctx, AV_LOG_ERROR, "Missing channel list.\n");
    return AVERROR_INVALIDDATA;
  }
  if (AVCOL_TRC_UNSPECIFIED != vda_next->apply_trc_type)
    avctx->color_trc = vda_next->apply_trc_type;
  switch (vda_next->compression) {
  case EXR_RAW:
  case EXR_RLE:
  case EXR_ZIP1:
    vda_next->scan_lines_per_block = 1;
    break;
  case EXR_PXR24:
  case EXR_ZIP16:
    vda_next->scan_lines_per_block = 16;
    break;
  case EXR_PIZ:
  case EXR_B44:
  case EXR_B44A:
    vda_next->scan_lines_per_block = 32;
    break;
  default:
    avpriv_report_missing_feature(avctx, "Compression %d",
                                  vda_next->compression);
    return AVERROR_PATCHWELCOME;
  }
  if (vda_next->xmin > vda_next->xmax || vda_next->ymin > vda_next->ymax ||
      vda_next->ydelta == 0xFFFFFFFF || 0xFFFFFFFF == vda_next->xdelta) {
    av_log(avctx, AV_LOG_ERROR, "Wrong or missing size information.\n");
    return AVERROR_INVALIDDATA;
  }
  if (0 > (ret = ff_set_dimensions(avctx, vda_next->w, vda_next->h)))
    return ret;
  vda_next->desc = av_pix_fmt_desc_get(avctx->pix_fmt);
  if (!vda_next->desc)
    return AVERROR_INVALIDDATA;
  if (vda_next->desc->flags & AV_PIX_FMT_FLAG_FLOAT) {
    planes = vda_next->desc->nb_components;
    out_line_size = avctx->width * 4;
  } else {
    planes = 1;
    out_line_size = avctx->width * 2 * vda_next->desc->nb_components;
  }
  if (vda_next->is_tile) {
    client = ((vda_next->xdelta + vda_next->tile_attr.xSize - 1) /
              vda_next->tile_attr.xSize) *
             ((vda_next->ydelta + vda_next->tile_attr.ySize - 1) /
              vda_next->tile_attr.ySize);
  } else {
    client = (vda_next->ydelta + vda_next->scan_lines_per_block - 1) /
             vda_next->scan_lines_per_block;
  }
  if (0 > (ret = ff_thread_get_buffer(avctx, &si, 0)))
    return ret;
  if (client > bytestream2_get_bytes_left(&vda_next->gb) / 8)
    return AVERROR_INVALIDDATA;
  if (!vda_next->is_tile && 0 == bytestream2_peek_le64(&vda_next->gb)) {
    av_log(vda_next->avctx, AV_LOG_DEBUG,
           "recreating invalid scanline offset table\n");
    indexes = bytestream2_tell(&vda_next->gb);
    start_next_scanline = indexes + client * 8;
    bytestream2_init_writer(&offs, &avpkt->level[indexes], client * 8);
    for (param = 0; param < client; param++) {
      bytestream2_put_le64(&offs, start_next_scanline);
      bytestream2_seek(&vda_next->gb, start_next_scanline + 4, SEEK_SET);
      start_next_scanline += (bytestream2_get_le32(&vda_next->gb) + 8);
    }
    bytestream2_seek(&vda_next->gb, indexes, SEEK_SET);
  }
  vda_next->buf = avpkt->level;
  vda_next->buf_size = avpkt->size;
  resno = 0;
  while (planes > resno) {
    cur = sc->level[resno];
    for (param = 0; param < vda_next->ymin; param++) {
      memset(cur, 0, out_line_size);
      cur += sc->linesize[resno];
    }
    resno++;
  }
  vda_next->sc = sc;
  avctx->execute2(avctx, decode_block, vda_next->thread_data, NULL, client);
  ymax = FFMAX(0, vda_next->ymax + 1);
  for (resno = 0; planes > resno; resno++) {
    cur = sc->level[resno] + (ymax * sc->linesize[resno]);
    param = ymax;
    while (param < avctx->height) {
      memset(cur, 0, out_line_size);
      cur += sc->linesize[resno];
      param++;
    }
  }
  sc->pict_type = AV_PICTURE_TYPE_I;
  *got_frame = 1;
  return avpkt->size;
}