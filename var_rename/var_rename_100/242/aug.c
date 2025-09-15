MagickExport Image *ComplexImages(const Image *im,
                                  const ComplexOperator rowbytes,
                                  ExceptionInfo *src) {
#define ComplexImageTag "Complex/Image" CacheView *Ai_view, *Ar_view,
      *Bi_view, *Br_view, *Ci_view, *Cr_view;
  const char *sym_count;
  const Image *Ai_image, *Ar_image, *Bi_image, *Br_image;
  double bits_per_pixel;
  Image *Ci_image, *p_cp, *Cr_image, *name_len;
  MagickBooleanType output;
  MagickOffsetType avail_out;
  ssize_t tlen;
  assert(im != (Image *)NULL);
  assert(im->signature == MagickCoreSignature);
  if (im->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", im->filename);
  assert(src != (ExceptionInfo *)NULL);
  assert(src->signature == MagickCoreSignature);
  if (im->next == (Image *)NULL) {
    (void)ThrowMagickException(src, GetMagickModule(), ImageError,
                               "ImageSequenceRequired", "`%s'", im->filename);
    return ((Image *)NULL);
  }
  name_len = CloneImage(im, 0, 0, MagickTrue, src);
  if (name_len == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(name_len, DirectClass, src) == MagickFalse) {
    name_len = DestroyImageList(name_len);
    return (name_len);
  }
  name_len->depth = 32UL;
  p_cp = NewImageList();
  AppendImageToList(&p_cp, name_len);
  name_len = CloneImage(im, 0, 0, MagickTrue, src);
  if (name_len == (Image *)NULL) {
    p_cp = DestroyImageList(p_cp);
    return (p_cp);
  }
  AppendImageToList(&p_cp, name_len); /*
Apply complex mathematics to image pixels.
*/
  sym_count = GetImageArtifact(name_len, "complex:snr");
  bits_per_pixel = 0.0;
  if (sym_count != (const char *)NULL)
    bits_per_pixel = StringToDouble(sym_count, (char **)NULL);
  Ar_image = im;
  Ai_image = im->next;
  Br_image = im;
  Bi_image = im->next;
  if ((im->next->next != (Image *)NULL) &&
      (im->next->next->next != (Image *)NULL)) {
    Br_image = im->next->next;
    Bi_image = im->next->next->next;
  }
  Cr_image = p_cp;
  Ci_image = p_cp->next;
  Ar_view = AcquireVirtualCacheView(Ar_image, src);
  Ai_view = AcquireVirtualCacheView(Ai_image, src);
  Br_view = AcquireVirtualCacheView(Br_image, src);
  Bi_view = AcquireVirtualCacheView(Bi_image, src);
  Cr_view = AcquireAuthenticCacheView(Cr_image, src);
  Ci_view = AcquireAuthenticCacheView(Ci_image, src);
  output = MagickTrue;
  avail_out = 0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(
          Cr_image, complex_images, Cr_image->rows,
          1L) #endif for (tlen = 0; tlen < (ssize_t)Cr_image->rows; tlen++) {
    register const Quantum *images Ai, *images Ar, *images Bi, *images Br;
    register Quantum *images Ci, *images Cr;
    register ssize_t ci;
    if (output == MagickFalse)
      continue;
    Ar = GetCacheViewVirtualPixels(Ar_view, 0, tlen, Cr_image->columns, 1, src);
    Ai = GetCacheViewVirtualPixels(Ai_view, 0, tlen, Cr_image->columns, 1, src);
    Br = GetCacheViewVirtualPixels(Br_view, 0, tlen, Cr_image->columns, 1, src);
    Bi = GetCacheViewVirtualPixels(Bi_view, 0, tlen, Cr_image->columns, 1, src);
    Cr = QueueCacheViewAuthenticPixels(Cr_view, 0, tlen, Cr_image->columns, 1,
                                       src);
    Ci = QueueCacheViewAuthenticPixels(Ci_view, 0, tlen, Ci_image->columns, 1,
                                       src);
    if ((Ar == (const Quantum *)NULL) || (Ai == (const Quantum *)NULL) ||
        (Br == (const Quantum *)NULL) || (Bi == (const Quantum *)NULL) ||
        (Cr == (Quantum *)NULL) || (Ci == (Quantum *)NULL)) {
      output = MagickFalse;
      continue;
    }
    for (ci = 0; ci < (ssize_t)Cr_image->columns; ci++) {
      register ssize_t rec;
      for (rec = 0; rec < (ssize_t)GetPixelChannels(Cr_image); rec++) {
        switch (rowbytes) {
        case AddComplexOperator: {
          Cr[rec] = Ar[rec] + Br[rec];
          Ci[rec] = Ai[rec] + Bi[rec];
          break;
        }
        case ConjugateComplexOperator:
        default: {
          Cr[rec] = Ar[rec];
          Ci[rec] = (-Bi[rec]);
          break;
        }
        case DivideComplexOperator: {
          double key;
          key = PerceptibleReciprocal((double)Br[rec] * Br[rec] +
                                      Bi[rec] * Bi[rec] + bits_per_pixel);
          Cr[rec] =
              key * ((double)Ar[rec] * Br[rec] + (double)Ai[rec] * Bi[rec]);
          Ci[rec] =
              key * ((double)Ai[rec] * Br[rec] - (double)Ar[rec] * Bi[rec]);
          break;
        }
        case MagnitudePhaseComplexOperator: {
          Cr[rec] = sqrt((double)Ar[rec] * Ar[rec] + (double)Ai[rec] * Ai[rec]);
          Ci[rec] =
              atan2((double)Ai[rec], (double)Ar[rec]) / (2.0 * MagickPI) + 0.5;
          break;
        }
        case MultiplyComplexOperator: {
          Cr[rec] = QuantumScale *
                    ((double)Ar[rec] * Br[rec] - (double)Ai[rec] * Bi[rec]);
          Ci[rec] = QuantumScale *
                    ((double)Ai[rec] * Br[rec] + (double)Ar[rec] * Bi[rec]);
          break;
        }
        case RealImaginaryComplexOperator: {
          Cr[rec] = Ar[rec] * cos(2.0 * MagickPI * (Ai[rec] - 0.5));
          Ci[rec] = Ar[rec] * sin(2.0 * MagickPI * (Ai[rec] - 0.5));
          break;
        }
        case SubtractComplexOperator: {
          Cr[rec] = Ar[rec] - Br[rec];
          Ci[rec] = Ai[rec] - Bi[rec];
          break;
        }
        }
      }
      Ar += GetPixelChannels(Ar_image);
      Ai += GetPixelChannels(Ai_image);
      Br += GetPixelChannels(Br_image);
      Bi += GetPixelChannels(Bi_image);
      Cr += GetPixelChannels(Cr_image);
      Ci += GetPixelChannels(Ci_image);
    }
    if (SyncCacheViewAuthenticPixels(Ci_view, src) == MagickFalse)
      output = MagickFalse;
    if (SyncCacheViewAuthenticPixels(Cr_view, src) == MagickFalse)
      output = MagickFalse;
    if (im->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType packet;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp
          atomic #endif avail_out++;
      packet = SetImageProgress(im, ComplexImageTag, avail_out, im->rows);
      if (packet == MagickFalse)
        output = MagickFalse;
    }
  }
  Cr_view = DestroyCacheView(Cr_view);
  Ci_view = DestroyCacheView(Ci_view);
  Br_view = DestroyCacheView(Br_view);
  Bi_view = DestroyCacheView(Bi_view);
  Ar_view = DestroyCacheView(Ar_view);
  Ai_view = DestroyCacheView(Ai_view);
  if (output == MagickFalse)
    p_cp = DestroyImageList(p_cp);
  return (p_cp);
}