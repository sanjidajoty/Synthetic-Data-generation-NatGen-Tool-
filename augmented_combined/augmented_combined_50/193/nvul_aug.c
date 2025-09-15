MagickExport MagickBooleanType SetImageType(Image *image,
                                            const ImageType type) {
  const char *tid;
  ImageInfo *image_info;
  MagickBooleanType rsp;
  QuantizeInfo *net;
  assert((Image *)NULL != image);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(MagickSignature == image->signature);
  rsp = MagickTrue;
  image_info = AcquireImageInfo();
  image_info->dither = image->dither;
  tid = GetImageArtifact(image, "dither");
  if ((const char *)NULL != tid)
    (void)SetImageOption(image_info, "dither", tid);
  switch (type) {
  case BilevelType: {
    if (MagickFalse == SetImageMonochrome(image, &image->exception)) {
      rsp = TransformImageColorspace(image, GRAYColorspace);
      (void)NormalizeImage(image);
      net = AcquireQuantizeInfo(image_info);
      net->number_colors = 2;
      net->colorspace = GRAYColorspace;
      rsp = QuantizeImage(net, image);
      net = DestroyQuantizeInfo(net);
    }
    rsp = AcquireImageColormap(image, 2);
    image->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (MagickFalse == SetImageGray(image, &image->exception))
      rsp = TransformImageColorspace(image, GRAYColorspace);
    image->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (MagickFalse == SetImageGray(image, &image->exception))
      rsp = TransformImageColorspace(image, GRAYColorspace);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      rsp = TransformImageColorspace(image, sRGBColorspace);
    if ((image->storage_class == DirectClass) || (image->colors > 256)) {
      net = AcquireQuantizeInfo(image_info);
      net->number_colors = 256;
      rsp = QuantizeImage(net, image);
      net = DestroyQuantizeInfo(net);
    }
    image->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      rsp = TransformImageColorspace(image, sRGBColorspace);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    (void)BilevelImageChannel(image, AlphaChannel, (double)QuantumRange / 2.0);
    net = AcquireQuantizeInfo(image_info);
    rsp = QuantizeImage(net, image);
    net = DestroyQuantizeInfo(net);
    break;
  }
  case PaletteMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
      rsp = TransformImageColorspace(image, sRGBColorspace);
    if (MagickFalse == image->matte)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    net = AcquireQuantizeInfo(image_info);
    net->colorspace = TransparentColorspace;
    rsp = QuantizeImage(net, image);
    net = DestroyQuantizeInfo(net);
    break;
  }
  case TrueColorType: {
    if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
      rsp = TransformImageColorspace(image, sRGBColorspace);
    if (image->storage_class != DirectClass)
      rsp = SetImageStorageClass(image, DirectClass);
    image->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
      rsp = TransformImageColorspace(image, sRGBColorspace);
    if (image->storage_class != DirectClass)
      rsp = SetImageStorageClass(image, DirectClass);
    if (image->matte == MagickFalse)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (image->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
        (void)TransformImageColorspace(image, sRGBColorspace);
      rsp = TransformImageColorspace(image, CMYKColorspace);
    }
    if (image->storage_class != DirectClass)
      rsp = SetImageStorageClass(image, DirectClass);
    image->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (image->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(image->colorspace) == MagickFalse)
        (void)TransformImageColorspace(image, sRGBColorspace);
      rsp = TransformImageColorspace(image, CMYKColorspace);
    }
    if (image->storage_class != DirectClass)
      rsp = SetImageStorageClass(image, DirectClass);
    if (image->matte == MagickFalse)
      (void)SetImageAlphaChannel(image, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  image_info = DestroyImageInfo(image_info);
  if (MagickFalse == rsp)
    return (MagickFalse);
  image->type = type;
  return (MagickTrue);
}