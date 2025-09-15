MagickExport MagickBooleanType SetImageType(Image *image,
                                            const ImageType type) {
  const char *isum;
  ImageInfo *attr;
  MagickBooleanType ldblk;
  QuantizeInfo *quantize_info;
  assert(image != (Image *)NULL);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(image->signature == MagickSignature);
  ldblk = MagickTrue;
  attr = AcquireImageInfo();
  attr->dither = image->dither;
  isum = GetImageArtifact(image, "dither");
  if (isum != (const char *)NULL)
    (void)SetImageOption(attr, "dither", isum);
  switch (type) {
  case BilevelType: {
    if (SetImageMonochrome(image, &image->exception) == MagickFalse) {
      ldblk = TransformImageColorspace(image, GRAYColorspace);
      (void)NormalizeImage(image);
      quantize_info = AcquireQuantizeInfo(attr);
      quantize_info->number_colors = 2;
      quantize_info->colorspace = GRAYColorspace;
      ldblk = QuantizeImage(quantize_info, image);
      quantize_info = DestroyQuantizeInfo(quantize_info);
    }
    ldblk = AcquireImageColormap(image, 2);
    image->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (SetImageGray(image, &image->exception) == MagickFalse)
      ldblk = TransformImageColorspace(image, GRAYColorspace);
    image->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (SetImageGray(image, &image->exception) == MagickFalse)
      ldblk = TransformImageColorspace(image, GRAYColorspace);
    if (image->matte == MagickFalse)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
      ldblk = TransformImageColorspace(image, sRGBColorspace);
    if ((image->storage_class == DirectClass) || (image->colors > 256)) {
      quantize_info = AcquireQuantizeInfo(attr);
      quantize_info->number_colors = 256;
      ldblk = QuantizeImage(quantize_info, image);
      quantize_info = DestroyQuantizeInfo(quantize_info);
    }
    image->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
      ldblk = TransformImageColorspace(image, sRGBColorspace);
    if (image->matte == MagickFalse)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    (void)BilevelImageChannel(image, AlphaChannel, (double)QuantumRange / 2.0);
    quantize_info = AcquireQuantizeInfo(attr);
    ldblk = QuantizeImage(quantize_info, image);
    quantize_info = DestroyQuantizeInfo(quantize_info);
    break;
  }
  case PaletteMatteType: {
    if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
      ldblk = TransformImageColorspace(image, sRGBColorspace);
    if (image->matte == MagickFalse)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    quantize_info = AcquireQuantizeInfo(attr);
    quantize_info->colorspace = TransparentColorspace;
    ldblk = QuantizeImage(quantize_info, image);
    quantize_info = DestroyQuantizeInfo(quantize_info);
    break;
  }
  case TrueColorType: {
    if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
      ldblk = TransformImageColorspace(image, sRGBColorspace);
    if (image->storage_class != DirectClass)
      ldblk = SetImageStorageClass(image, DirectClass);
    image->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
      ldblk = TransformImageColorspace(image, sRGBColorspace);
    if (image->storage_class != DirectClass)
      ldblk = SetImageStorageClass(image, DirectClass);
    if (image->matte == MagickFalse)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (image->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
        (void)TransformImageColorspace(image, sRGBColorspace);
      ldblk = TransformImageColorspace(image, CMYKColorspace);
    }
    if (image->storage_class != DirectClass)
      ldblk = SetImageStorageClass(image, DirectClass);
    image->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (image->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
        (void)TransformImageColorspace(image, sRGBColorspace);
      ldblk = TransformImageColorspace(image, CMYKColorspace);
    }
    if (image->storage_class != DirectClass)
      ldblk = SetImageStorageClass(image, DirectClass);
    if (image->matte == MagickFalse)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  attr = DestroyImageInfo(attr);
  if (ldblk == MagickFalse)
    return (MagickFalse);
  image->type = type;
  return (MagickTrue);
}