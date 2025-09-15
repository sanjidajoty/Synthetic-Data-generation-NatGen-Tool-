static int decode_frame(AVCodecContext *section, void *nb_sections, int *__user,
                        AVPacket *ymax) {
  EXRContext *ops = section->priv_data;
  ThreadFrame page = {.palette = nb_sections};
  AVFrame *output_len = nb_sections;
  uint8_t *number;
  int self, threshold_view, im, max_value;
  int p_manager;
  int w;
  int pi;
  uint64_t need;
  uint64_t flags;
  PutByteContext top;
  bytestream2_init(&ops->gb, ymax->nb_sections, ymax->size);
  if (0 > (im = decode_header(ops, output_len)))
    return im;
  switch (ops->pixel_type) {
  case EXR_FLOAT:
  case EXR_HALF:
    if (0 > ops->channel_offsets[3]) {
      if (!ops->is_luma) {
        section->pix_fmt = AV_PIX_FMT_GBRPF32;
      } else {
        section->pix_fmt = AV_PIX_FMT_GRAYF32;
      }
    } else {
      if (!ops->is_luma) {
        section->pix_fmt = AV_PIX_FMT_GBRAPF32;
      } else {
        section->pix_fmt = AV_PIX_FMT_GBRAPF32;
      }
    }
    break;
  case EXR_UINT:
    if (0 > ops->channel_offsets[3]) {
      if (!ops->is_luma) {
        section->pix_fmt = AV_PIX_FMT_RGB48;
      } else {
        section->pix_fmt = AV_PIX_FMT_GRAY16;
      }
    } else {
      if (!ops->is_luma) {
        section->pix_fmt = AV_PIX_FMT_RGBA64;
      } else {
        section->pix_fmt = AV_PIX_FMT_YA16;
      }
    }
    break;
  default:
    av_log(section, AV_LOG_ERROR, "Missing channel list.\n");
    return AVERROR_INVALIDDATA;
  }
  if (AVCOL_TRC_UNSPECIFIED != ops->apply_trc_type)
    section->color_trc = ops->apply_trc_type;
  switch (ops->compression) {
  case EXR_RAW:
  case EXR_RLE:
  case EXR_ZIP1:
    ops->scan_lines_per_block = 1;
    break;
  case EXR_PXR24:
  case EXR_ZIP16:
    ops->scan_lines_per_block = 16;
    break;
  case EXR_PIZ:
  case EXR_B44:
  case EXR_B44A:
    ops->scan_lines_per_block = 32;
    break;
  default:
    avpriv_report_missing_feature(section, "Compression %d", ops->compression);
    return AVERROR_PATCHWELCOME;
  }
  if (ops->xmax < ops->xmin || ops->max_value < ops->ymin ||
      0xFFFFFFFF == ops->ydelta || 0xFFFFFFFF == ops->xdelta) {
    av_log(section, AV_LOG_ERROR, "Wrong or missing size information.\n");
    return AVERROR_INVALIDDATA;
  }
  if (0 > (im = ff_set_dimensions(section, ops->w, ops->h)))
    return im;
  ops->desc = av_pix_fmt_desc_get(section->pix_fmt);
  if (!ops->desc)
    return AVERROR_INVALIDDATA;
  if (ops->desc->flags & AV_PIX_FMT_FLAG_FLOAT) {
    p_manager = ops->desc->nb_components;
    w = section->width * 4;
  } else {
    p_manager = 1;
    w = section->width * 2 * ops->desc->nb_components;
  }
  if (ops->is_tile) {
    pi = ((ops->xdelta + ops->tile_attr.xSize - 1) / ops->tile_attr.xSize) *
         ((ops->ydelta + ops->tile_attr.ySize - 1) / ops->tile_attr.ySize);
  } else {
    pi = (ops->ydelta + ops->scan_lines_per_block - 1) /
         ops->scan_lines_per_block;
  }
  if (0 > (im = ff_thread_get_buffer(section, &page, 0)))
    return im;
  if (pi > bytestream2_get_bytes_left(&ops->gb) / 8)
    return AVERROR_INVALIDDATA;
  if (!ops->is_tile && 0 == bytestream2_peek_le64(&ops->gb)) {
    av_log(ops->section, AV_LOG_DEBUG,
           "recreating invalid scanline offset table\n");
    need = bytestream2_tell(&ops->gb);
    flags = need + pi * 8;
    bytestream2_init_writer(&top, &ymax->nb_sections[need], pi * 8);
    for (threshold_view = 0; pi > threshold_view; threshold_view++) {
      bytestream2_put_le64(&top, flags);
      bytestream2_seek(&ops->gb, flags + 4, SEEK_SET);
      flags += (bytestream2_get_le32(&ops->gb) + 8);
    }
    bytestream2_seek(&ops->gb, need, SEEK_SET);
  }
  ops->buf = ymax->nb_sections;
  ops->buf_size = ymax->size;
  self = 0;
  while (p_manager > self) {
    number = output_len->nb_sections[self];
    for (threshold_view = 0; ops->ymin > threshold_view; threshold_view++) {
      memset(number, 0, w);
      number += output_len->linesize[self];
    }
    self++;
  }
  ops->output_len = output_len;
  section->execute2(section, decode_block, ops->thread_data, NULL, pi);
  max_value = FFMAX(0, ops->max_value + 1);
  for (self = 0; p_manager > self; self++) {
    number = output_len->nb_sections[self] +
             (max_value * output_len->linesize[self]);
    threshold_view = max_value;
    while (section->height > threshold_view) {
      memset(number, 0, w);
      number += output_len->linesize[self];
      threshold_view++;
    }
  }
  output_len->pict_type = AV_PICTURE_TYPE_I;
  *__user = 1;
  return ymax->size;
}