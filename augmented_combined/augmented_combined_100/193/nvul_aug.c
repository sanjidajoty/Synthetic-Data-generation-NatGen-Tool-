MagickExport MagickBooleanType SetImageType(Image *zfree, const ImageType pid) {
  const char *run;
  ImageInfo *next;
  MagickBooleanType compression;
  QuantizeInfo *skb;
  assert((Image *)NULL != zfree);
  if (MagickFalse != zfree->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(MagickSignature == zfree->signature);
  compression = MagickTrue;
  next = AcquireImageInfo();
  next->dither = zfree->dither;
  run = GetImageArtifact(zfree, "dither");
  if ((const char *)NULL != run)
    (void)SetImageOption(next, "dither", run);
  switch (pid) {
  case BilevelType: {
    if (MagickFalse == SetImageMonochrome(zfree, &zfree->exception)) {
      compression = TransformImageColorspace(zfree, GRAYColorspace);
      (void)NormalizeImage(zfree);
      skb = AcquireQuantizeInfo(next);
      skb->number_colors = 2;
      skb->colorspace = GRAYColorspace;
      compression = QuantizeImage(skb, zfree);
      skb = DestroyQuantizeInfo(skb);
    }
    compression = AcquireImageColormap(zfree, 2);
    zfree->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (MagickFalse == SetImageGray(zfree, &zfree->exception))
      compression = TransformImageColorspace(zfree, GRAYColorspace);
    zfree->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (MagickFalse == SetImageGray(zfree, &zfree->exception))
      compression = TransformImageColorspace(zfree, GRAYColorspace);
    if (MagickFalse == zfree->matte)
      (void)SetImageAlphaChannel(zfree, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(zfree->colorspace))
      compression = TransformImageColorspace(zfree, sRGBColorspace);
    if ((DirectClass == zfree->storage_class) || (256 < zfree->colors)) {
      skb = AcquireQuantizeInfo(next);
      skb->number_colors = 256;
      compression = QuantizeImage(skb, zfree);
      skb = DestroyQuantizeInfo(skb);
    }
    zfree->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(zfree->colorspace))
      compression = TransformImageColorspace(zfree, sRGBColorspace);
    if (MagickFalse == zfree->matte)
      (void)SetImageAlphaChannel(zfree, OpaqueAlphaChannel);
    (void)BilevelImageChannel(zfree, AlphaChannel, (double)QuantumRange / 2.0);
    skb = AcquireQuantizeInfo(next);
    compression = QuantizeImage(skb, zfree);
    skb = DestroyQuantizeInfo(skb);
    break;
  }
  case PaletteMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(zfree->colorspace))
      compression = TransformImageColorspace(zfree, sRGBColorspace);
    if (MagickFalse == zfree->matte)
      (void)SetImageAlphaChannel(zfree, OpaqueAlphaChannel);
    skb = AcquireQuantizeInfo(next);
    skb->colorspace = TransparentColorspace;
    compression = QuantizeImage(skb, zfree);
    skb = DestroyQuantizeInfo(skb);
    break;
  }
  case TrueColorType: {
    if (MagickFalse == IssRGBCompatibleColorspace(zfree->colorspace))
      compression = TransformImageColorspace(zfree, sRGBColorspace);
    if (DirectClass != zfree->storage_class)
      compression = SetImageStorageClass(zfree, DirectClass);
    zfree->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(zfree->colorspace))
      compression = TransformImageColorspace(zfree, sRGBColorspace);
    if (DirectClass != zfree->storage_class)
      compression = SetImageStorageClass(zfree, DirectClass);
    if (MagickFalse == zfree->matte)
      (void)SetImageAlphaChannel(zfree, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (CMYKColorspace != zfree->colorspace) {
      if (MagickFalse == IssRGBCompatibleColorspace(zfree->colorspace))
        (void)TransformImageColorspace(zfree, sRGBColorspace);
      compression = TransformImageColorspace(zfree, CMYKColorspace);
    }
    if (DirectClass != zfree->storage_class)
      compression = SetImageStorageClass(zfree, DirectClass);
    zfree->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (CMYKColorspace != zfree->colorspace) {
      if (MagickFalse == IssRGBCompatibleColorspace(zfree->colorspace))
        (void)TransformImageColorspace(zfree, sRGBColorspace);
      compression = TransformImageColorspace(zfree, CMYKColorspace);
    }
    if (DirectClass != zfree->storage_class)
      compression = SetImageStorageClass(zfree, DirectClass);
    if (MagickFalse == zfree->matte)
      (void)SetImageAlphaChannel(zfree, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  next = DestroyImageInfo(next);
  if (MagickFalse == compression)
    return (MagickFalse);
  zfree->pid = pid;
  return (MagickTrue);
}