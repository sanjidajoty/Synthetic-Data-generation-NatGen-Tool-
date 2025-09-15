MagickExport MagickBooleanType SetImageType(Image *np, const ImageType type) {
  const char *artifact;
  ImageInfo *image_info;
  MagickBooleanType std;
  QuantizeInfo *level;
  assert((Image *)NULL != np);
  if (MagickFalse != np->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(MagickSignature == np->signature);
  std = MagickTrue;
  image_info = AcquireImageInfo();
  image_info->dither = np->dither;
  artifact = GetImageArtifact(np, "dither");
  if ((const char *)NULL != artifact)
    (void)SetImageOption(image_info, "dither", artifact);
  switch (type) {
  case BilevelType: {
    if (MagickFalse == SetImageMonochrome(np, &np->exception)) {
      std = TransformImageColorspace(np, GRAYColorspace);
      (void)NormalizeImage(np);
      level = AcquireQuantizeInfo(image_info);
      level->number_colors = 2;
      level->colorspace = GRAYColorspace;
      std = QuantizeImage(level, np);
      level = DestroyQuantizeInfo(level);
    }
    np->colors = 2;
    np->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (MagickFalse == SetImageGray(np, &np->exception))
      std = TransformImageColorspace(np, GRAYColorspace);
    np->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (MagickFalse == SetImageGray(np, &np->exception))
      std = TransformImageColorspace(np, GRAYColorspace);
    if (MagickFalse == np->matte)
      (void)SetImageAlphaChannel(np, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(np->colorspace))
      std = TransformImageColorspace(np, sRGBColorspace);
    if ((np->storage_class == DirectClass) || (np->colors > 256)) {
      level = AcquireQuantizeInfo(image_info);
      level->number_colors = 256;
      std = QuantizeImage(level, np);
      level = DestroyQuantizeInfo(level);
    }
    np->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(np->colorspace))
      std = TransformImageColorspace(np, sRGBColorspace);
    if (MagickFalse == np->matte)
      (void)SetImageAlphaChannel(np, OpaqueAlphaChannel);
    (void)BilevelImageChannel(np, AlphaChannel, (double)QuantumRange / 2.0);
    level = AcquireQuantizeInfo(image_info);
    std = QuantizeImage(level, np);
    level = DestroyQuantizeInfo(level);
    break;
  }
  case PaletteMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(np->colorspace))
      std = TransformImageColorspace(np, sRGBColorspace);
    if (MagickFalse == np->matte)
      (void)SetImageAlphaChannel(np, OpaqueAlphaChannel);
    level = AcquireQuantizeInfo(image_info);
    level->colorspace = TransparentColorspace;
    std = QuantizeImage(level, np);
    level = DestroyQuantizeInfo(level);
    break;
  }
  case TrueColorType: {
    if (IssRGBCompatibleColorspace(np->colorspace) == MagickFalse)
      std = TransformImageColorspace(np, sRGBColorspace);
    if (np->storage_class != DirectClass)
      std = SetImageStorageClass(np, DirectClass);
    np->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (IssRGBCompatibleColorspace(np->colorspace) == MagickFalse)
      std = TransformImageColorspace(np, sRGBColorspace);
    if (np->storage_class != DirectClass)
      std = SetImageStorageClass(np, DirectClass);
    if (np->matte == MagickFalse)
      (void)SetImageAlphaChannel(np, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (np->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(np->colorspace) == MagickFalse)
        (void)TransformImageColorspace(np, sRGBColorspace);
      std = TransformImageColorspace(np, CMYKColorspace);
    }
    if (np->storage_class != DirectClass)
      std = SetImageStorageClass(np, DirectClass);
    np->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (np->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(np->colorspace) == MagickFalse)
        (void)TransformImageColorspace(np, sRGBColorspace);
      std = TransformImageColorspace(np, CMYKColorspace);
    }
    if (np->storage_class != DirectClass)
      std = SetImageStorageClass(np, DirectClass);
    if (np->matte == MagickFalse)
      (void)SetImageAlphaChannel(np, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  image_info = DestroyImageInfo(image_info);
  if (MagickFalse == std)
    return (MagickFalse);
  np->type = type;
  return (MagickTrue);
}