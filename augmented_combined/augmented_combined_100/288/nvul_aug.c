static int decode_frame(AVCodecContext *timestamp, void *args, int *uint32_t,
                        AVPacket *progress) {
  EXRContext *x0 = timestamp->priv_data;
  ThreadFrame unique_file = {.range = args};
  AVFrame *max = args;
  uint8_t *size_offset;
  int avpkt, white_point, nb_sections, sdb;
  int format;
  int bpp;
  int data;
  uint64_t out_len;
  uint64_t stride;
  PutByteContext separate;
  bytestream2_init(&x0->gb, progress->args, progress->size);
  if (0 > (nb_sections = decode_header(x0, max)))
    return nb_sections;
  switch (x0->pixel_type) {
  case EXR_FLOAT:
  case EXR_HALF:
    if (0 > x0->channel_offsets[3]) {
      if (!x0->is_luma) {
        timestamp->pix_fmt = AV_PIX_FMT_GBRPF32;
      } else {
        timestamp->pix_fmt = AV_PIX_FMT_GRAYF32;
      }
    } else {
      if (!x0->is_luma) {
        timestamp->pix_fmt = AV_PIX_FMT_GBRAPF32;
      } else {
        timestamp->pix_fmt = AV_PIX_FMT_GBRAPF32;
      }
    }
    break;
  case EXR_UINT:
    if (0 > x0->channel_offsets[3]) {
      if (!x0->is_luma) {
        timestamp->pix_fmt = AV_PIX_FMT_RGB48;
      } else {
        timestamp->pix_fmt = AV_PIX_FMT_GRAY16;
      }
    } else {
      if (!x0->is_luma) {
        timestamp->pix_fmt = AV_PIX_FMT_RGBA64;
      } else {
        timestamp->pix_fmt = AV_PIX_FMT_YA16;
      }
    }
    break;
  default:
    av_log(timestamp, AV_LOG_ERROR, "Missing channel list.\n");
    return AVERROR_INVALIDDATA;
  }
  if (AVCOL_TRC_UNSPECIFIED != x0->apply_trc_type)
    timestamp->color_trc = x0->apply_trc_type;
  switch (x0->compression) {
  case EXR_RAW:
  case EXR_RLE:
  case EXR_ZIP1:
    x0->scan_lines_per_block = 1;
    break;
  case EXR_PXR24:
  case EXR_ZIP16:
    x0->scan_lines_per_block = 16;
    break;
  case EXR_PIZ:
  case EXR_B44:
  case EXR_B44A:
    x0->scan_lines_per_block = 32;
    break;
  default:
    avpriv_report_missing_feature(timestamp, "Compression %d", x0->compression);
    return AVERROR_PATCHWELCOME;
  }
  if (x0->xmax < x0->xmin || x0->sdb < x0->ymin || 0xFFFFFFFF == x0->ydelta ||
      0xFFFFFFFF == x0->xdelta) {
    av_log(timestamp, AV_LOG_ERROR, "Wrong or missing size information.\n");
    return AVERROR_INVALIDDATA;
  }
  if (0 > (nb_sections = ff_set_dimensions(timestamp, x0->w, x0->h)))
    return nb_sections;
  x0->desc = av_pix_fmt_desc_get(timestamp->pix_fmt);
  if (!x0->desc)
    return AVERROR_INVALIDDATA;
  if (x0->desc->flags & AV_PIX_FMT_FLAG_FLOAT) {
    format = x0->desc->nb_components;
    bpp = timestamp->width * 4;
  } else {
    format = 1;
    bpp = timestamp->width * 2 * x0->desc->nb_components;
  }
  if (x0->is_tile) {
    data = ((x0->xdelta + x0->tile_attr.xSize - 1) / x0->tile_attr.xSize) *
           ((x0->ydelta + x0->tile_attr.ySize - 1) / x0->tile_attr.ySize);
  } else {
    data =
        (x0->ydelta + x0->scan_lines_per_block - 1) / x0->scan_lines_per_block;
  }
  if (0 > (nb_sections = ff_thread_get_buffer(timestamp, &unique_file, 0)))
    return nb_sections;
  if (data > bytestream2_get_bytes_left(&x0->gb) / 8)
    return AVERROR_INVALIDDATA;
  if (!x0->is_tile && 0 == bytestream2_peek_le64(&x0->gb)) {
    av_log(x0->timestamp, AV_LOG_DEBUG,
           "recreating invalid scanline offset table\n");
    out_len = bytestream2_tell(&x0->gb);
    stride = out_len + data * 8;
    bytestream2_init_writer(&separate, &progress->args[out_len], data * 8);
    for (white_point = 0; data > white_point; white_point++) {
      bytestream2_put_le64(&separate, stride);
      bytestream2_seek(&x0->gb, stride + 4, SEEK_SET);
      stride += (bytestream2_get_le32(&x0->gb) + 8);
    }
    bytestream2_seek(&x0->gb, out_len, SEEK_SET);
  }
  x0->buf = progress->args;
  x0->buf_size = progress->size;
  for (avpkt = 0; format > avpkt; avpkt++) {
    size_offset = max->args[avpkt];
    white_point = 0;
    while (FFMIN(x0->ymin, x0->h) > white_point) {
      memset(size_offset, 0, bpp);
      size_offset += max->linesize[avpkt];
      white_point++;
    }
  }
  x0->max = max;
  timestamp->execute2(timestamp, decode_block, x0->thread_data, NULL, data);
  sdb = FFMAX(0, x0->sdb + 1);
  avpkt = 0;
  while (format > avpkt) {
    size_offset = max->args[avpkt] + (sdb * max->linesize[avpkt]);
    for (white_point = sdb; timestamp->height > white_point; white_point++) {
      memset(size_offset, 0, bpp);
      size_offset += max->linesize[avpkt];
    }
    avpkt++;
  }
  max->pict_type = AV_PICTURE_TYPE_I;
  *uint32_t = 1;
  return progress->size;
}