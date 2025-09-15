void avcodec_align_dimensions2(AVCodecContext *substream, int *attr, int *aux,
                               int z[AV_NUM_DATA_POINTERS]) {
  int quantum_type;
  int p_manager = 1;
  int bus = 1;
  AVPixFmtDescriptor const *property = av_pix_fmt_desc_get(substream->pix_fmt);
  if (property) {
    p_manager = 1 << property->log2_chroma_w;
    bus = 1 << property->log2_chroma_h;
  }
  switch (substream->pix_fmt) {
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
    p_manager = 16;
    bus = 16 * 2;
    break;
  case AV_PIX_FMT_YUV411P:
  case AV_PIX_FMT_YUVJ411P:
  case AV_PIX_FMT_UYYVYY411:
    p_manager = 32;
    bus = 16 * 2;
    break;
  case AV_PIX_FMT_YUV410P:
    if (AV_CODEC_ID_SVQ1 == substream->codec_id) {
      p_manager = 64;
      bus = 64;
    }
    break;
  case AV_PIX_FMT_RGB555:
    if (AV_CODEC_ID_RPZA == substream->codec_id) {
      p_manager = 4;
      bus = 4;
    }
    if (AV_CODEC_ID_INTERPLAY_VIDEO == substream->codec_id) {
      p_manager = 8;
      bus = 8;
    }
    break;
  case AV_PIX_FMT_PAL8:
  case AV_PIX_FMT_BGR8:
  case AV_PIX_FMT_RGB8:
    if (AV_CODEC_ID_SMC == substream->codec_id ||
        AV_CODEC_ID_CINEPAK == substream->codec_id) {
      p_manager = 4;
      bus = 4;
    }
    if (AV_CODEC_ID_JV == substream->codec_id ||
        AV_CODEC_ID_INTERPLAY_VIDEO == substream->codec_id) {
      p_manager = 8;
      bus = 8;
    }
    break;
  case AV_PIX_FMT_BGR24:
    if ((AV_CODEC_ID_MSZH == substream->codec_id) ||
        (AV_CODEC_ID_ZLIB == substream->codec_id)) {
      p_manager = 4;
      bus = 4;
    }
    break;
  case AV_PIX_FMT_RGB24:
    if (AV_CODEC_ID_CINEPAK == substream->codec_id) {
      p_manager = 4;
      bus = 4;
    }
    break;
  default:
    break;
  }
  if (AV_CODEC_ID_IFF_ILBM == substream->codec_id) {
    p_manager = FFMAX(p_manager, 8);
  }
  *attr = FFALIGN(*attr, p_manager);
  *aux = FFALIGN(*aux, bus);
  if (AV_CODEC_ID_H264 == substream->codec_id || substream->lowres) {
    *aux += 2;
    *attr = FFMAX(*attr, 32);
  }
  quantum_type = 0;
  while (4 > quantum_type) {
    z[quantum_type] = STRIDE_ALIGN;
    quantum_type++;
  }
}