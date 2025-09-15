MagickExport MagickBooleanType SetImageType(Image *image,
                                            const ImageType type) {
  const char *artifact;
  ImageInfo *image_info;
  MagickBooleanType status;
  QuantizeInfo *quantize_info;
  assert((Image *)NULL != image);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(MagickSignature == image->signature);
  status = MagickTrue;
  image_info = AcquireImageInfo();
  image_info->dither = image->dither;
  artifact = GetImageArtifact(image, "dither");
  if ((const char *)NULL != artifact)
    (void)SetImageOption(image_info, "dither", artifact);
  switch (type) {
  case BilevelType: {
    if (MagickFalse == SetImageMonochrome(image, &image->exception)) {
      status = TransformImageColorspace(image, GRAYColorspace);
      (void)NormalizeImage(image);
      quantize_info = AcquireQuantizeInfo(image_info);
      quantize_info->number_colors = 2;
      quantize_info->colorspace = GRAYColorspace;
      status = QuantizeImage(quantize_info, image);
      quantize_info = DestroyQuantizeInfo(quantize_info);
    }
    status = AcquireImageColormap(image, 2);
    image->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (MagickFalse == SetImageGray(image, &image->exception))
      status = TransformImageColorspace(image, GRAYColorspace);
    image->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (MagickFalse == SetImageGray(image, &image->exception))
      status = TransformImageColorspace(image, GRAYColorspace);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      status = TransformImageColorspace(image, sRGBColorspace);
    if ((DirectClass == image->storage_class) || (256 < image->colors)) {
      quantize_info = AcquireQuantizeInfo(image_info);
      quantize_info->number_colors = 256;
      status = QuantizeImage(quantize_info, image);
      quantize_info = DestroyQuantizeInfo(quantize_info);
    }
    image->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      status = TransformImageColorspace(image, sRGBColorspace);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    (void)BilevelImageChannel(image, AlphaChannel, (double)QuantumRange / 2.0);
    quantize_info = AcquireQuantizeInfo(image_info);
    status = QuantizeImage(quantize_info, image);
    quantize_info = DestroyQuantizeInfo(quantize_info);
    break;
  }
  case PaletteMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      status = TransformImageColorspace(image, sRGBColorspace);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    quantize_info = AcquireQuantizeInfo(image_info);
    quantize_info->colorspace = TransparentColorspace;
    status = QuantizeImage(quantize_info, image);
    quantize_info = DestroyQuantizeInfo(quantize_info);
    break;
  }
  case TrueColorType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      status = TransformImageColorspace(image, sRGBColorspace);
    if (DirectClass != image->storage_class)
      status = SetImageStorageClass(image, DirectClass);
    image->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      status = TransformImageColorspace(image, sRGBColorspace);
    if (DirectClass != image->storage_class)
      status = SetImageStorageClass(image, DirectClass);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (CMYKColorspace != image->colorspace) {
      if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
        (void)TransformImageColorspace(image, sRGBColorspace);
      status = TransformImageColorspace(image, CMYKColorspace);
    }
    if (DirectClass != image->storage_class)
      status = SetImageStorageClass(image, DirectClass);
    image->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (CMYKColorspace != image->colorspace) {
      if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
        (void)TransformImageColorspace(image, sRGBColorspace);
      status = TransformImageColorspace(image, CMYKColorspace);
    }
    if (DirectClass != image->storage_class)
      status = SetImageStorageClass(image, DirectClass);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  image_info = DestroyImageInfo(image_info);
  if (MagickFalse == status)
    return (MagickFalse);
  image->type = type;
  return (MagickTrue);
}