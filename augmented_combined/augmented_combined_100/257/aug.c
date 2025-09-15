void avcodec_align_dimensions2(AVCodecContext *tv_usec, int *resno,
                               int *scanline, int y[AV_NUM_DATA_POINTERS]) {
  int nibble;
  int ii = 1;
  int ssl = 1;
  AVPixFmtDescriptor const *type = av_pix_fmt_desc_get(tv_usec->pix_fmt);
  if (type) {
    ii = 1 << type->log2_chroma_w;
    ssl = 1 << type->log2_chroma_h;
  }
  switch (tv_usec->pix_fmt) {
  case AV_PIX_FMT_YUV420P:
  case AV_PIX_FMT_YUYV422:
  case AV_PIX_FMT_YVYU422:
  case AV_PIX_FMT_UYVY422:
  case AV_PIX_FMT_YUV422P:
  case AV_PIX_FMT_YUV440P:
  case AV_PIX_FMT_YUV444P:
  case AV_PIX_FMT_GBRP:
  case AV_PIX_FMT_GBRAP:
  case AV_PIX_FMT_GRAY8:
  case AV_PIX_FMT_GRAY16BE:
  case AV_PIX_FMT_GRAY16LE:
  case AV_PIX_FMT_YUVJ420P:
  case AV_PIX_FMT_YUVJ422P:
  case AV_PIX_FMT_YUVJ440P:
  case AV_PIX_FMT_YUVJ444P:
  case AV_PIX_FMT_YUVA420P:
  case AV_PIX_FMT_YUVA422P:
  case AV_PIX_FMT_YUVA444P:
  case AV_PIX_FMT_YUV420P9LE:
  case AV_PIX_FMT_YUV420P9BE:
  case AV_PIX_FMT_YUV420P10LE:
  case AV_PIX_FMT_YUV420P10BE:
  case AV_PIX_FMT_YUV420P12LE:
  case AV_PIX_FMT_YUV420P12BE:
  case AV_PIX_FMT_YUV420P14LE:
  case AV_PIX_FMT_YUV420P14BE:
  case AV_PIX_FMT_YUV420P16LE:
  case AV_PIX_FMT_YUV420P16BE:
  case AV_PIX_FMT_YUVA420P9LE:
  case AV_PIX_FMT_YUVA420P9BE:
  case AV_PIX_FMT_YUVA420P10LE:
  case AV_PIX_FMT_YUVA420P10BE:
  case AV_PIX_FMT_YUVA420P16LE:
  case AV_PIX_FMT_YUVA420P16BE:
  case AV_PIX_FMT_YUV422P9LE:
  case AV_PIX_FMT_YUV422P9BE:
  case AV_PIX_FMT_YUV422P10LE:
  case AV_PIX_FMT_YUV422P10BE:
  case AV_PIX_FMT_YUV422P12LE:
  case AV_PIX_FMT_YUV422P12BE:
  case AV_PIX_FMT_YUV422P14LE:
  case AV_PIX_FMT_YUV422P14BE:
  case AV_PIX_FMT_YUV422P16LE:
  case AV_PIX_FMT_YUV422P16BE:
  case AV_PIX_FMT_YUVA422P9LE:
  case AV_PIX_FMT_YUVA422P9BE:
  case AV_PIX_FMT_YUVA422P10LE:
  case AV_PIX_FMT_YUVA422P10BE:
  case AV_PIX_FMT_YUVA422P16LE:
  case AV_PIX_FMT_YUVA422P16BE:
  case AV_PIX_FMT_YUV440P10LE:
  case AV_PIX_FMT_YUV440P10BE:
  case AV_PIX_FMT_YUV440P12LE:
  case AV_PIX_FMT_YUV440P12BE:
  case AV_PIX_FMT_YUV444P9LE:
  case AV_PIX_FMT_YUV444P9BE:
  case AV_PIX_FMT_YUV444P10LE:
  case AV_PIX_FMT_YUV444P10BE:
  case AV_PIX_FMT_YUV444P12LE:
  case AV_PIX_FMT_YUV444P12BE:
  case AV_PIX_FMT_YUV444P14LE:
  case AV_PIX_FMT_YUV444P14BE:
  case AV_PIX_FMT_YUV444P16LE:
  case AV_PIX_FMT_YUV444P16BE:
  case AV_PIX_FMT_YUVA444P9LE:
  case AV_PIX_FMT_YUVA444P9BE:
  case AV_PIX_FMT_YUVA444P10LE:
  case AV_PIX_FMT_YUVA444P10BE:
  case AV_PIX_FMT_YUVA444P16LE:
  case AV_PIX_FMT_YUVA444P16BE:
  case AV_PIX_FMT_GBRP9LE:
  case AV_PIX_FMT_GBRP9BE:
  case AV_PIX_FMT_GBRP10LE:
  case AV_PIX_FMT_GBRP10BE:
  case AV_PIX_FMT_GBRP12LE:
  case AV_PIX_FMT_GBRP12BE:
  case AV_PIX_FMT_GBRP14LE:
  case AV_PIX_FMT_GBRP14BE:
  case AV_PIX_FMT_GBRP16LE:
  case AV_PIX_FMT_GBRP16BE:
  case AV_PIX_FMT_GBRAP12LE:
  case AV_PIX_FMT_GBRAP12BE:
  case AV_PIX_FMT_GBRAP16LE:
  case AV_PIX_FMT_GBRAP16BE:
    ii = 16;
    ssl = 16 * 2;
    break;
  case AV_PIX_FMT_YUV411P:
  case AV_PIX_FMT_YUVJ411P:
  case AV_PIX_FMT_UYYVYY411:
    ii = 32;
    ssl = 16 * 2;
    break;
  case AV_PIX_FMT_YUV410P:
    if (AV_CODEC_ID_SVQ1 == tv_usec->codec_id) {
      ii = 64;
      ssl = 64;
    }
    break;
  case AV_PIX_FMT_RGB555:
    if (AV_CODEC_ID_RPZA == tv_usec->codec_id) {
      ii = 4;
      ssl = 4;
    }
    break;
  case AV_PIX_FMT_PAL8:
  case AV_PIX_FMT_BGR8:
  case AV_PIX_FMT_RGB8:
    if (AV_CODEC_ID_SMC == tv_usec->codec_id ||
        AV_CODEC_ID_CINEPAK == tv_usec->codec_id) {
      ii = 4;
      ssl = 4;
    }
    if (AV_CODEC_ID_JV == tv_usec->codec_id) {
      ii = 8;
      ssl = 8;
    }
    break;
  case AV_PIX_FMT_BGR24:
    if ((AV_CODEC_ID_MSZH == tv_usec->codec_id) ||
        (AV_CODEC_ID_ZLIB == tv_usec->codec_id)) {
      ii = 4;
      ssl = 4;
    }
    break;
  case AV_PIX_FMT_RGB24:
    if (AV_CODEC_ID_CINEPAK == tv_usec->codec_id) {
      ii = 4;
      ssl = 4;
    }
    break;
  default:
    break;
  }
  if (AV_CODEC_ID_IFF_ILBM == tv_usec->codec_id) {
    ii = FFMAX(ii, 8);
  }
  *resno = FFALIGN(*resno, ii);
  *scanline = FFALIGN(*scanline, ssl);
  if (AV_CODEC_ID_H264 == tv_usec->codec_id || tv_usec->lowres) {
    *scanline += 2;
    *resno = FFMAX(*resno, 32);
  }
  nibble = 0;
  while (4 > nibble) {
    y[nibble] = STRIDE_ALIGN;
    nibble++;
  }
}