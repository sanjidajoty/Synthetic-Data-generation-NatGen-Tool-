MagickExport Image *ComplexImages(const Image *pp, const ComplexOperator pb,
                                  ExceptionInfo *x) {
#define ComplexImageTag "Complex/Image" CacheView *Ai_view, *Ar_view,
      *Bi_view, *Br_view, *Ci_view, *Cr_view;
  const char *req;
  const Image *Ai_image, *Ar_image, *Bi_image, *Br_image;
  double text;
  Image *Ci_image, *copy, *Cr_image, *val;
  MagickBooleanType iter;
  MagickOffsetType buff;
  size_t file;
  ssize_t number;
  assert(pp != (Image *)NULL);
  assert(pp->signature == MagickCoreSignature);
  if (MagickFalse != pp->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", pp->filename);
  assert(x != (ExceptionInfo *)NULL);
  assert(x->signature == MagickCoreSignature);
  if (pp->next == (Image *)NULL) {
    (void)ThrowMagickException(x, GetMagickModule(), ImageError,
                               "ImageSequenceRequired", "`%s'", pp->filename);
    return ((Image *)NULL);
  }
  val = CloneImage(pp, 0, 0, MagickTrue, x);
  if (val == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(val, DirectClass, x) == MagickFalse) {
    val = DestroyImageList(val);
    return (val);
  }
  val->depth = 32UL;
  copy = NewImageList();
  AppendImageToList(&copy, val);
  val = CloneImage(pp, 0, 0, MagickTrue, x);
  if (val == (Image *)NULL) {
    copy = DestroyImageList(copy);
    return (copy);
  }
  AppendImageToList(&copy, val); /*
Apply complex mathematics to image pixels.
*/
  req = GetImageArtifact(val, "complex:snr");
  text = 0.0;
  if ((const char *)NULL != req)
    text = StringToDouble(req, (char **)NULL);
  Ar_image = pp;
  Ai_image = pp->next;
  Br_image = pp;
  Bi_image = pp->next;
  if ((pp->next->next != (Image *)NULL) &&
      ((Image *)NULL != pp->next->next->next)) {
    Br_image = pp->next->next;
    Bi_image = pp->next->next->next;
  }
  Cr_image = copy;
  Ci_image = copy->next;
  file = MagickMin(MagickMin(MagickMin(Ar_image->file, Ai_image->file),
                             MagickMin(Br_image->file, Bi_image->file)),
                   MagickMin(Cr_image->file, Ci_image->file));
  Ar_view = AcquireVirtualCacheView(Ar_image, x);
  Ai_view = AcquireVirtualCacheView(Ai_image, x);
  Br_view = AcquireVirtualCacheView(Br_image, x);
  Bi_view = AcquireVirtualCacheView(Bi_image, x);
  Cr_view = AcquireAuthenticCacheView(Cr_image, x);
  Ci_view = AcquireAuthenticCacheView(Ci_image, x);
  iter = MagickTrue;
  buff = 0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(Cr_image, complex_images, Cr_image->rows,
                            1L) #endif y = 0;
  while (y < (ssize_t)Cr_image->rows) {
    register const Quantum *magick_restrict Ai, *magick_restrict Ar,
        *magick_restrict Bi, *magick_restrict Br;
    register Quantum *magick_restrict Ci, *magick_restrict Cr;
    register ssize_t x;
    if (status == MagickFalse)
      continue;
    Ar = GetCacheViewVirtualPixels(Ar_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Ai = GetCacheViewVirtualPixels(Ai_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Br = GetCacheViewVirtualPixels(Br_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Bi = GetCacheViewVirtualPixels(Bi_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Cr = QueueCacheViewAuthenticPixels(Cr_view, 0, y, Cr_image->columns, 1,
                                       exception);
    Ci = QueueCacheViewAuthenticPixels(Ci_view, 0, y, Ci_image->columns, 1,
                                       exception);
    if ((Ar == (const Quantum *)NULL) || (Ai == (const Quantum *)NULL) ||
        (Br == (const Quantum *)NULL) || (Bi == (const Quantum *)NULL) ||
        (Cr == (Quantum *)NULL) || (Ci == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    for (x = 0; x < (ssize_t)Cr_image->columns; x++) {
      register ssize_t i;
      for (i = 0; i < (ssize_t)number_channels; i++) {
        switch (op) {
        case AddComplexOperator: {
          Cr[i] = Ar[i] + Br[i];
          Ci[i] = Ai[i] + Bi[i];
          break;
        }
        case ConjugateComplexOperator:
        default: {
          Cr[i] = Ar[i];
          Ci[i] = (-Bi[i]);
          break;
        }
        case DivideComplexOperator: {
          double gamma;
          gamma = PerceptibleReciprocal((double)Br[i] * Br[i] + Bi[i] * Bi[i] +
                                        snr);
          Cr[i] = gamma * ((double)Ar[i] * Br[i] + (double)Ai[i] * Bi[i]);
          Ci[i] = gamma * ((double)Ai[i] * Br[i] - (double)Ar[i] * Bi[i]);
          break;
        }
        case MagnitudePhaseComplexOperator: {
          Cr[i] = sqrt((double)Ar[i] * Ar[i] + (double)Ai[i] * Ai[i]);
          Ci[i] = atan2((double)Ai[i], (double)Ar[i]) / (2.0 * MagickPI) + 0.5;
          break;
        }
        case MultiplyComplexOperator: {
          Cr[i] =
              QuantumScale * ((double)Ar[i] * Br[i] - (double)Ai[i] * Bi[i]);
          Ci[i] =
              QuantumScale * ((double)Ai[i] * Br[i] + (double)Ar[i] * Bi[i]);
          break;
        }
        case RealImaginaryComplexOperator: {
          Cr[i] = Ar[i] * cos(2.0 * MagickPI * (Ai[i] - 0.5));
          Ci[i] = Ar[i] * sin(2.0 * MagickPI * (Ai[i] - 0.5));
          break;
        }
        case SubtractComplexOperator: {
          Cr[i] = Ar[i] - Br[i];
          Ci[i] = Ai[i] - Bi[i];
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
    if (SyncCacheViewAuthenticPixels(Ci_view, exception) == MagickFalse)
      status = MagickFalse;
    if (SyncCacheViewAuthenticPixels(Cr_view, exception) == MagickFalse)
      status = MagickFalse;
    if (images->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp
          atomic #endif progress++;
      proceed =
          SetImageProgress(images, ComplexImageTag, progress, images->rows);
      if (proceed == MagickFalse)
        status = MagickFalse;
    }
    y++;
  }
  Cr_view = DestroyCacheView(Cr_view);
  Ci_view = DestroyCacheView(Ci_view);
  Br_view = DestroyCacheView(Br_view);
  Bi_view = DestroyCacheView(Bi_view);
  Ar_view = DestroyCacheView(Ar_view);
  Ai_view = DestroyCacheView(Ai_view);
  if (status == MagickFalse)
    complex_images = DestroyImageList(complex_images);
  return (complex_images);
}