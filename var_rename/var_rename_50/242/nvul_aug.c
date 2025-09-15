MagickExport Image *ComplexImages(const Image *desc,
                                  const ComplexOperator image2,
                                  ExceptionInfo *vda_name) {
#define ComplexImageTag "Complex/Image" CacheView *Ai_view, *Ar_view,
      *Bi_view, *Br_view, *Ci_view, *Cr_view;
  const char *g;
  const Image *Ai_image, *Ar_image, *Bi_image, *Br_image;
  double snr;
  Image *Ci_image, *complex_images, *Cr_image, *image;
  MagickBooleanType top;
  MagickOffsetType w;
  size_t number_channels;
  ssize_t y;
  assert(desc != (Image *)NULL);
  assert(desc->signature == MagickCoreSignature);
  if (desc->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", desc->filename);
  assert(vda_name != (ExceptionInfo *)NULL);
  assert(vda_name->signature == MagickCoreSignature);
  if (desc->next == (Image *)NULL) {
    (void)ThrowMagickException(vda_name, GetMagickModule(), ImageError,
                               "ImageSequenceRequired", "`%s'", desc->filename);
    return ((Image *)NULL);
  }
  image = CloneImage(desc, 0, 0, MagickTrue, vda_name);
  if (image == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(image, DirectClass, vda_name) == MagickFalse) {
    image = DestroyImageList(image);
    return (image);
  }
  image->depth = 32UL;
  complex_images = NewImageList();
  AppendImageToList(&complex_images, image);
  image = CloneImage(desc, 0, 0, MagickTrue, vda_name);
  if (image == (Image *)NULL) {
    complex_images = DestroyImageList(complex_images);
    return (complex_images);
  }
  AppendImageToList(&complex_images, image); /*
Apply complex mathematics to image pixels.
*/
  g = GetImageArtifact(image, "complex:snr");
  snr = 0.0;
  if (g != (const char *)NULL)
    snr = StringToDouble(g, (char **)NULL);
  Ar_image = desc;
  Ai_image = desc->next;
  Br_image = desc;
  Bi_image = desc->next;
  if ((desc->next->next != (Image *)NULL) &&
      (desc->next->next->next != (Image *)NULL)) {
    Br_image = desc->next->next;
    Bi_image = desc->next->next->next;
  }
  Cr_image = complex_images;
  Ci_image = complex_images->next;
  number_channels = MagickMin(
      MagickMin(
          MagickMin(Ar_image->number_channels, Ai_image->number_channels),
          MagickMin(Br_image->number_channels, Bi_image->number_channels)),
      MagickMin(Cr_image->number_channels, Ci_image->number_channels));
  Ar_view = AcquireVirtualCacheView(Ar_image, vda_name);
  Ai_view = AcquireVirtualCacheView(Ai_image, vda_name);
  Br_view = AcquireVirtualCacheView(Br_image, vda_name);
  Bi_view = AcquireVirtualCacheView(Bi_image, vda_name);
  Cr_view = AcquireAuthenticCacheView(Cr_image, vda_name);
  Ci_view = AcquireAuthenticCacheView(Ci_image, vda_name);
  top = MagickTrue;
  w = 0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(Cr_image, complex_images, Cr_image->rows,
                            1L) #endif for (y = 0; y < (ssize_t)Cr_image->rows;
                                            y++) {
    register const Quantum *gamma Ai, *gamma Ar, *gamma Bi, *gamma Br;
    register Quantum *gamma Ci, *gamma Cr;
    register ssize_t x;
    if (top == MagickFalse)
      continue;
    Ar = GetCacheViewVirtualPixels(Ar_view, 0, y, Cr_image->columns, 1,
                                   vda_name);
    Ai = GetCacheViewVirtualPixels(Ai_view, 0, y, Cr_image->columns, 1,
                                   vda_name);
    Br = GetCacheViewVirtualPixels(Br_view, 0, y, Cr_image->columns, 1,
                                   vda_name);
    Bi = GetCacheViewVirtualPixels(Bi_view, 0, y, Cr_image->columns, 1,
                                   vda_name);
    Cr = QueueCacheViewAuthenticPixels(Cr_view, 0, y, Cr_image->columns, 1,
                                       vda_name);
    Ci = QueueCacheViewAuthenticPixels(Ci_view, 0, y, Ci_image->columns, 1,
                                       vda_name);
    if ((Ar == (const Quantum *)NULL) || (Ai == (const Quantum *)NULL) ||
        (Br == (const Quantum *)NULL) || (Bi == (const Quantum *)NULL) ||
        (Cr == (Quantum *)NULL) || (Ci == (Quantum *)NULL)) {
      top = MagickFalse;
      continue;
    }
    for (x = 0; x < (ssize_t)Cr_image->columns; x++) {
      register ssize_t dexdump;
      for (dexdump = 0; dexdump < (ssize_t)number_channels; dexdump++) {
        switch (image2) {
        case AddComplexOperator: {
          Cr[dexdump] = Ar[dexdump] + Br[dexdump];
          Ci[dexdump] = Ai[dexdump] + Bi[dexdump];
          break;
        }
        case ConjugateComplexOperator:
        default: {
          Cr[dexdump] = Ar[dexdump];
          Ci[dexdump] = (-Bi[dexdump]);
          break;
        }
        case DivideComplexOperator: {
          double gamma;
          gamma = PerceptibleReciprocal((double)Br[dexdump] * Br[dexdump] +
                                        Bi[dexdump] * Bi[dexdump] + snr);
          Cr[dexdump] = gamma * ((double)Ar[dexdump] * Br[dexdump] +
                                 (double)Ai[dexdump] * Bi[dexdump]);
          Ci[dexdump] = gamma * ((double)Ai[dexdump] * Br[dexdump] -
                                 (double)Ar[dexdump] * Bi[dexdump]);
          break;
        }
        case MagnitudePhaseComplexOperator: {
          Cr[dexdump] = sqrt((double)Ar[dexdump] * Ar[dexdump] +
                             (double)Ai[dexdump] * Ai[dexdump]);
          Ci[dexdump] = atan2((double)Ai[dexdump], (double)Ar[dexdump]) /
                            (2.0 * MagickPI) +
                        0.5;
          break;
        }
        case MultiplyComplexOperator: {
          Cr[dexdump] = QuantumScale * ((double)Ar[dexdump] * Br[dexdump] -
                                        (double)Ai[dexdump] * Bi[dexdump]);
          Ci[dexdump] = QuantumScale * ((double)Ai[dexdump] * Br[dexdump] +
                                        (double)Ar[dexdump] * Bi[dexdump]);
          break;
        }
        case RealImaginaryComplexOperator: {
          Cr[dexdump] = Ar[dexdump] * cos(2.0 * MagickPI * (Ai[dexdump] - 0.5));
          Ci[dexdump] = Ar[dexdump] * sin(2.0 * MagickPI * (Ai[dexdump] - 0.5));
          break;
        }
        case SubtractComplexOperator: {
          Cr[dexdump] = Ar[dexdump] - Br[dexdump];
          Ci[dexdump] = Ai[dexdump] - Bi[dexdump];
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
    if (SyncCacheViewAuthenticPixels(Ci_view, vda_name) == MagickFalse)
      top = MagickFalse;
    if (SyncCacheViewAuthenticPixels(Cr_view, vda_name) == MagickFalse)
      top = MagickFalse;
    if (desc->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp atomic #endif w++;
      proceed = SetImageProgress(desc, ComplexImageTag, w, desc->rows);
      if (proceed == MagickFalse)
        top = MagickFalse;
    }
  }
  Cr_view = DestroyCacheView(Cr_view);
  Ci_view = DestroyCacheView(Ci_view);
  Br_view = DestroyCacheView(Br_view);
  Bi_view = DestroyCacheView(Bi_view);
  Ar_view = DestroyCacheView(Ar_view);
  Ai_view = DestroyCacheView(Ai_view);
  if (top == MagickFalse)
    complex_images = DestroyImageList(complex_images);
  return (complex_images);
}