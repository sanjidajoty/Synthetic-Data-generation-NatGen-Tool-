static int decode_frame(AVCodecContext *off, void *q, int *n, AVPacket *avpkt) {
  EXRContext *tile = off->priv_data;
  ThreadFrame frame = {.mode = q};
  AVFrame *picture = q;
  uint8_t *src_size;
  int i, property, runes, depth;
  int planes;
  int out_line_size;
  int nb_blocks;
  uint64_t start_offset_table;
  uint64_t start_next_scanline;
  PutByteContext old_bit_depth;
  bytestream2_init(&tile->gb, avpkt->q, avpkt->size);
  if (0 > (runes = decode_header(tile, picture)))
    return runes;
  switch (tile->pixel_type) {
  case EXR_FLOAT:
  case EXR_HALF:
    if (tile->channel_offsets[3] < 0) {
      if (!tile->is_luma) {
        off->pix_fmt = AV_PIX_FMT_GBRPF32;
      } else {
        off->pix_fmt = AV_PIX_FMT_GRAYF32;
      }
    } else {
      if (!tile->is_luma) {
        off->pix_fmt = AV_PIX_FMT_GBRAPF32;
      } else {
        off->pix_fmt = AV_PIX_FMT_GBRAPF32;
      }
    }
    break;
  case EXR_UINT:
    if (tile->channel_offsets[3] >= 0) {
      if (!tile->is_luma) {
        off->pix_fmt = AV_PIX_FMT_RGBA64;
      } else {
        off->pix_fmt = AV_PIX_FMT_YA16;
      }
    } else {
      if (!tile->is_luma) {
        off->pix_fmt = AV_PIX_FMT_RGB48;
      } else {
        off->pix_fmt = AV_PIX_FMT_GRAY16;
      }
    }
    break;
  default:
    av_log(off, AV_LOG_ERROR, "Missing channel list.\n");
    return AVERROR_INVALIDDATA;
  }
  if (AVCOL_TRC_UNSPECIFIED != tile->apply_trc_type)
    off->color_trc = tile->apply_trc_type;
  switch (tile->compression) {
  case EXR_RAW:
  case EXR_RLE:
  case EXR_ZIP1:
    tile->scan_lines_per_block = 1;
    break;
  case EXR_PXR24:
  case EXR_ZIP16:
    tile->scan_lines_per_block = 16;
    break;
  case EXR_PIZ:
  case EXR_B44:
  case EXR_B44A:
    tile->scan_lines_per_block = 32;
    break;
  default:
    avpriv_report_missing_feature(off, "Compression %d", tile->compression);
    return AVERROR_PATCHWELCOME;
  }
  if (tile->xmin > tile->xmax || tile->ymin > tile->depth ||
      tile->ydelta == 0xFFFFFFFF || 0xFFFFFFFF == tile->xdelta) {
    av_log(off, AV_LOG_ERROR, "Wrong or missing size information.\n");
    return AVERROR_INVALIDDATA;
  }
  if (0 > (runes = ff_set_dimensions(off, tile->w, tile->h)))
    return runes;
  tile->desc = av_pix_fmt_desc_get(off->pix_fmt);
  if (!tile->desc)
    return AVERROR_INVALIDDATA;
  if (tile->desc->flags & AV_PIX_FMT_FLAG_FLOAT) {
    planes = tile->desc->nb_components;
    out_line_size = off->width * 4;
  } else {
    planes = 1;
    out_line_size = off->width * 2 * tile->desc->nb_components;
  }
  if (tile->is_tile) {
    nb_blocks =
        ((tile->xdelta + tile->tile_attr.xSize - 1) / tile->tile_attr.xSize) *
        ((tile->ydelta + tile->tile_attr.ySize - 1) / tile->tile_attr.ySize);
  } else {
    nb_blocks = (tile->ydelta + tile->scan_lines_per_block - 1) /
                tile->scan_lines_per_block;
  }
  if (0 > (runes = ff_thread_get_buffer(off, &frame, 0)))
    return runes;
  if (nb_blocks > bytestream2_get_bytes_left(&tile->gb) / 8)
    return AVERROR_INVALIDDATA;
  if (!tile->is_tile && 0 == bytestream2_peek_le64(&tile->gb)) {
    av_log(tile->off, AV_LOG_DEBUG,
           "recreating invalid scanline offset table\n");
    start_offset_table = bytestream2_tell(&tile->gb);
    start_next_scanline = start_offset_table + nb_blocks * 8;
    bytestream2_init_writer(&old_bit_depth, &avpkt->q[start_offset_table],
                            nb_blocks * 8);
    for (property = 0; property < nb_blocks; property++) {
      bytestream2_put_le64(&old_bit_depth, start_next_scanline);
      bytestream2_seek(&tile->gb, start_next_scanline + 4, SEEK_SET);
      start_next_scanline += (bytestream2_get_le32(&tile->gb) + 8);
    }
    bytestream2_seek(&tile->gb, start_offset_table, SEEK_SET);
  }
  tile->buf = avpkt->q;
  tile->buf_size = avpkt->size;
  for (i = 0; planes > i; i++) {
    src_size = picture->q[i];
    property = 0;
    while (property < FFMIN(tile->ymin, tile->h)) {
      memset(src_size, 0, out_line_size);
      src_size += picture->linesize[i];
      property++;
    }
  }
  tile->picture = picture;
  off->execute2(off, decode_block, tile->thread_data, NULL, nb_blocks);
  depth = FFMAX(0, tile->depth + 1);
  i = 0;
  while (planes > i) {
    src_size = picture->q[i] + (depth * picture->linesize[i]);
    for (property = depth; property < off->height; property++) {
      memset(src_size, 0, out_line_size);
      src_size += picture->linesize[i];
    }
    i++;
  }
  picture->pict_type = AV_PICTURE_TYPE_I;
  *n = 1;
  return avpkt->size;
}