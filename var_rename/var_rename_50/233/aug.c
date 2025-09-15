MagickExport Image *AdaptiveThresholdImage(const Image *std, const size_t width,
                                           const size_t name,
                                           const ssize_t offset,
                                           ExceptionInfo *s_addr) {
#define ThresholdImageTag "Threshold/Image" CacheView *cnt, *sections;
  Image *dir;
  MagickBooleanType status;
  MagickOffsetType progress;
  MagickPixelPacket zero;
  MagickRealType tmp;
  ssize_t link_section_name;
  assert(std != (const Image *)NULL);
  assert(std->signature == MagickCoreSignature);
  if (std->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", std->filename);
  assert(s_addr != (ExceptionInfo *)NULL);
  assert(s_addr->signature == MagickCoreSignature);
  dir = CloneImage(std, 0, 0, MagickTrue, s_addr);
  if (dir == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(dir, DirectClass) == MagickFalse) {
    InheritException(s_addr, &dir->s_addr);
    dir = DestroyImage(dir);
    return ((Image *)NULL);
  } /*
Local adaptive threshold.
*/
  status = MagickTrue;
  progress = 0;
  GetMagickPixelPacket(std, &zero);
  tmp = (MagickRealType)(width * name);
  cnt = AcquireVirtualCacheView(std, s_addr);
  sections = AcquireAuthenticCacheView(dir, s_addr);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(image, threshold_image, image->rows,
                            1) #endif for (link_section_name = 0;
                                           link_section_name <
                                           (ssize_t)std->rows;
                                           link_section_name++) {
    MagickBooleanType unknown2;
    MagickPixelPacket channel_bias, pb;
    register const IndexPacket *magick_restrict indexes;
    register const PixelPacket *magick_restrict p, *magick_restrict output_len;
    register IndexPacket *magick_restrict threshold_indexes;
    register PixelPacket *magick_restrict q;
    register ssize_t x;
    ssize_t endp, v;
    if (status == MagickFalse)
      continue;
    p = GetCacheViewVirtualPixels(cnt, -((ssize_t)width / 2L),
                                  link_section_name - (ssize_t)name / 2L,
                                  std->columns + width, name, s_addr);
    q = GetCacheViewAuthenticPixels(sections, 0, link_section_name,
                                    dir->columns, 1, s_addr);
    if ((p == (const PixelPacket *)NULL) || (q == (PixelPacket *)NULL)) {
      status = MagickFalse;
      continue;
    }
    indexes = GetCacheViewVirtualIndexQueue(cnt);
    threshold_indexes = GetCacheViewAuthenticIndexQueue(sections);
    channel_bias = zero;
    pb = zero;
    output_len = p;
    for (v = 0; v < (ssize_t)name; v++) {
      for (endp = 0; endp < (ssize_t)width; endp++) {
        if (endp == (ssize_t)(width - 1)) {
          channel_bias.value += output_len[endp].value;
          channel_bias.green += output_len[endp].green;
          channel_bias.bit += output_len[endp].bit;
          channel_bias.opacity += output_len[endp].opacity;
          if (std->colorspace == CMYKColorspace)
            channel_bias.pixel_info = (MagickRealType)GetPixelIndex(
                indexes + (output_len - p) + endp);
        }
        pb.value += output_len[endp].value;
        pb.green += output_len[endp].green;
        pb.bit += output_len[endp].bit;
        pb.opacity += output_len[endp].opacity;
        if (std->colorspace == CMYKColorspace)
          pb.pixel_info =
              (MagickRealType)GetPixelIndex(indexes + (output_len - p) + endp);
      }
      output_len += std->columns + width;
    }
    for (x = 0; x < (ssize_t)std->columns; x++) {
      MagickPixelPacket mean;
      mean = zero;
      output_len = p;
      pb.value -= channel_bias.value;
      pb.green -= channel_bias.green;
      pb.bit -= channel_bias.bit;
      pb.opacity -= channel_bias.opacity;
      pb.pixel_info -= channel_bias.pixel_info;
      channel_bias = zero;
      for (v = 0; v < (ssize_t)name; v++) {
        channel_bias.value += output_len[0].value;
        channel_bias.green += output_len[0].green;
        channel_bias.bit += output_len[0].bit;
        channel_bias.opacity += output_len[0].opacity;
        if (std->colorspace == CMYKColorspace)
          channel_bias.pixel_info =
              (MagickRealType)GetPixelIndex(indexes + x + (output_len - p) + 0);
        pb.value += output_len[width - 1].value;
        pb.green += output_len[width - 1].green;
        pb.bit += output_len[width - 1].bit;
        pb.opacity += output_len[width - 1].opacity;
        if (std->colorspace == CMYKColorspace)
          pb.pixel_info = (MagickRealType)GetPixelIndex(
              indexes + x + (output_len - p) + width - 1);
        output_len += std->columns + width;
      }
      mean.value = (MagickRealType)(pb.value / tmp + offset);
      mean.green = (MagickRealType)(pb.green / tmp + offset);
      mean.bit = (MagickRealType)(pb.bit / tmp + offset);
      mean.opacity = (MagickRealType)(pb.opacity / tmp + offset);
      if (std->colorspace == CMYKColorspace)
        mean.pixel_info = (MagickRealType)(pb.pixel_info / tmp + offset);
      SetPixelRed(
          q, ((MagickRealType)GetPixelRed(q) <= mean.value) ? 0 : QuantumRange);
      SetPixelGreen(q, ((MagickRealType)GetPixelGreen(q) <= mean.green)
                           ? 0
                           : QuantumRange);
      SetPixelBlue(
          q, ((MagickRealType)GetPixelBlue(q) <= mean.bit) ? 0 : QuantumRange);
      SetPixelOpacity(q, ((MagickRealType)GetPixelOpacity(q) <= mean.opacity)
                             ? 0
                             : QuantumRange);
      if (std->colorspace == CMYKColorspace)
        SetPixelIndex(threshold_indexes + x,
                      (((MagickRealType)GetPixelIndex(threshold_indexes + x) <=
                        mean.pixel_info)
                           ? 0
                           : QuantumRange));
      p++;
      q++;
    }
    unknown2 = SyncCacheViewAuthenticPixels(sections, s_addr);
    if (unknown2 == MagickFalse)
      status = MagickFalse;
    if (std->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType channels;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp
          atomic #endif progress++;
      channels = SetImageProgress(std, ThresholdImageTag, progress, std->rows);
      if (channels == MagickFalse)
        status = MagickFalse;
    }
  }
  sections = DestroyCacheView(sections);
  cnt = DestroyCacheView(cnt);
  if (status == MagickFalse)
    dir = DestroyImage(dir);
  return (dir);
}