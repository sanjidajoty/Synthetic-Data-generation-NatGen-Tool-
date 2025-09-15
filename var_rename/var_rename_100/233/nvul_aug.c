MagickExport Image *AdaptiveThresholdImage(const Image *tail,
                                           const size_t rsp_iov,
                                           const size_t buf_size,
                                           const ssize_t m,
                                           ExceptionInfo *read_info) {
#define ThresholdImageTag "Threshold/Image" CacheView *output_len, *context;
  Image *env;
  MagickBooleanType resp_buftype;
  MagickOffsetType prog;
  MagickPixelPacket magic;
  MagickRealType sockfd;
  ssize_t tv_sec;
  assert(tail != (const Image *)NULL);
  assert(tail->signature == MagickCoreSignature);
  if (tail->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", tail->filename);
  assert(read_info != (ExceptionInfo *)NULL);
  assert(read_info->signature == MagickCoreSignature);
  env = CloneImage(tail, 0, 0, MagickTrue, read_info);
  if (env == (Image *)NULL)
    return ((Image *)NULL);
  if (rsp_iov == 0)
    return (env);
  if (SetImageStorageClass(env, DirectClass) == MagickFalse) {
    InheritException(read_info, &env->read_info);
    env = DestroyImage(env);
    return ((Image *)NULL);
  } /*
Local adaptive threshold.
*/
  resp_buftype = MagickTrue;
  prog = 0;
  GetMagickPixelPacket(tail, &magic);
  sockfd = (MagickRealType)(rsp_iov * buf_size);
  output_len = AcquireVirtualCacheView(tail, read_info);
  context = AcquireAuthenticCacheView(env, read_info);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(
          image, threshold_image, image->rows,
          1) #endif for (tv_sec = 0; tv_sec < (ssize_t)tail->rows; tv_sec++) {
    MagickBooleanType quantum_type;
    MagickPixelPacket sections, psd_info;
    register const IndexPacket *ldblk stack;
    register const PixelPacket *ldblk y, *ldblk progress;
    register IndexPacket *ldblk bus;
    register PixelPacket *ldblk buff;
    register ssize_t suffix_len;
    ssize_t method, quantum;
    if (resp_buftype == MagickFalse)
      continue;
    y = GetCacheViewVirtualPixels(output_len, -((ssize_t)rsp_iov / 2L),
                                  tv_sec - (ssize_t)buf_size / 2L,
                                  tail->columns + rsp_iov, buf_size, read_info);
    buff = GetCacheViewAuthenticPixels(context, 0, tv_sec, env->columns, 1,
                                       read_info);
    if ((y == (const PixelPacket *)NULL) || (buff == (PixelPacket *)NULL)) {
      resp_buftype = MagickFalse;
      continue;
    }
    stack = GetCacheViewVirtualIndexQueue(output_len);
    bus = GetCacheViewAuthenticIndexQueue(context);
    sections = magic;
    psd_info = magic;
    progress = y;
    for (quantum = 0; quantum < (ssize_t)buf_size; quantum++) {
      for (method = 0; method < (ssize_t)rsp_iov; method++) {
        if (method == (ssize_t)(rsp_iov - 1)) {
          sections.user_nodemask += progress[method].user_nodemask;
          sections.uc += progress[method].uc;
          sections.nl += progress[method].nl;
          sections.pmt += progress[method].pmt;
          if (tail->colorspace == CMYKColorspace)
            sections.out_size =
                (MagickRealType)GetPixelIndex(stack + (progress - y) + method);
        }
        psd_info.user_nodemask += progress[method].user_nodemask;
        psd_info.uc += progress[method].uc;
        psd_info.nl += progress[method].nl;
        psd_info.pmt += progress[method].pmt;
        if (tail->colorspace == CMYKColorspace)
          psd_info.out_size =
              (MagickRealType)GetPixelIndex(stack + (progress - y) + method);
      }
      progress += tail->columns + rsp_iov;
    }
    for (suffix_len = 0; suffix_len < (ssize_t)tail->columns; suffix_len++) {
      MagickPixelPacket ii;
      ii = magic;
      progress = y;
      psd_info.user_nodemask -= sections.user_nodemask;
      psd_info.uc -= sections.uc;
      psd_info.nl -= sections.nl;
      psd_info.pmt -= sections.pmt;
      psd_info.out_size -= sections.out_size;
      sections = magic;
      for (quantum = 0; quantum < (ssize_t)buf_size; quantum++) {
        sections.user_nodemask += progress[0].user_nodemask;
        sections.uc += progress[0].uc;
        sections.nl += progress[0].nl;
        sections.pmt += progress[0].pmt;
        if (tail->colorspace == CMYKColorspace)
          sections.out_size = (MagickRealType)GetPixelIndex(stack + suffix_len +
                                                            (progress - y) + 0);
        psd_info.user_nodemask += progress[rsp_iov - 1].user_nodemask;
        psd_info.uc += progress[rsp_iov - 1].uc;
        psd_info.nl += progress[rsp_iov - 1].nl;
        psd_info.pmt += progress[rsp_iov - 1].pmt;
        if (tail->colorspace == CMYKColorspace)
          psd_info.out_size = (MagickRealType)GetPixelIndex(
              stack + suffix_len + (progress - y) + rsp_iov - 1);
        progress += tail->columns + rsp_iov;
      }
      ii.user_nodemask = (MagickRealType)(psd_info.user_nodemask / sockfd + m);
      ii.uc = (MagickRealType)(psd_info.uc / sockfd + m);
      ii.nl = (MagickRealType)(psd_info.nl / sockfd + m);
      ii.pmt = (MagickRealType)(psd_info.pmt / sockfd + m);
      if (tail->colorspace == CMYKColorspace)
        ii.out_size = (MagickRealType)(psd_info.out_size / sockfd + m);
      SetPixelRed(buff, ((MagickRealType)GetPixelRed(buff) <= ii.user_nodemask)
                            ? 0
                            : QuantumRange);
      SetPixelGreen(buff, ((MagickRealType)GetPixelGreen(buff) <= ii.uc)
                              ? 0
                              : QuantumRange);
      SetPixelBlue(buff, ((MagickRealType)GetPixelBlue(buff) <= ii.nl)
                             ? 0
                             : QuantumRange);
      SetPixelOpacity(buff, ((MagickRealType)GetPixelOpacity(buff) <= ii.pmt)
                                ? 0
                                : QuantumRange);
      if (tail->colorspace == CMYKColorspace)
        SetPixelIndex(
            bus + suffix_len,
            (((MagickRealType)GetPixelIndex(bus + suffix_len) <= ii.out_size)
                 ? 0
                 : QuantumRange));
      y++;
      buff++;
    }
    quantum_type = SyncCacheViewAuthenticPixels(context, read_info);
    if (quantum_type == MagickFalse)
      resp_buftype = MagickFalse;
    if (tail->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType endp;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp atomic #endif prog++;
      endp = SetImageProgress(tail, ThresholdImageTag, prog, tail->rows);
      if (endp == MagickFalse)
        resp_buftype = MagickFalse;
    }
  }
  context = DestroyCacheView(context);
  output_len = DestroyCacheView(output_len);
  if (resp_buftype == MagickFalse)
    env = DestroyImage(env);
  return (env);
}