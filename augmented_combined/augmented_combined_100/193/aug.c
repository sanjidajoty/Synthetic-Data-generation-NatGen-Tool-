MagickExport MagickBooleanType SetImageType(Image *suffix_len,
                                            const ImageType id) {
  const char *argc;
  ImageInfo *channels;
  MagickBooleanType types_size;
  QuantizeInfo *ts;
  assert((Image *)NULL != suffix_len);
  if (MagickFalse != suffix_len->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(MagickSignature == suffix_len->signature);
  types_size = MagickTrue;
  channels = AcquireImageInfo();
  channels->dither = suffix_len->dither;
  argc = GetImageArtifact(suffix_len, "dither");
  if ((const char *)NULL != argc)
    (void)SetImageOption(channels, "dither", argc);
  switch (id) {
  case BilevelType: {
    if (MagickFalse == SetImageMonochrome(suffix_len, &suffix_len->exception)) {
      types_size = TransformImageColorspace(suffix_len, GRAYColorspace);
      (void)NormalizeImage(suffix_len);
      ts = AcquireQuantizeInfo(channels);
      ts->number_colors = 2;
      ts->colorspace = GRAYColorspace;
      types_size = QuantizeImage(ts, suffix_len);
      ts = DestroyQuantizeInfo(ts);
    }
    suffix_len->colors = 2;
    suffix_len->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (MagickFalse == SetImageGray(suffix_len, &suffix_len->exception))
      types_size = TransformImageColorspace(suffix_len, GRAYColorspace);
    suffix_len->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (MagickFalse == SetImageGray(suffix_len, &suffix_len->exception))
      types_size = TransformImageColorspace(suffix_len, GRAYColorspace);
    if (MagickFalse == suffix_len->matte)
      (void)SetImageAlphaChannel(suffix_len, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(suffix_len->colorspace))
      types_size = TransformImageColorspace(suffix_len, sRGBColorspace);
    if ((DirectClass == suffix_len->storage_class) ||
        (256 < suffix_len->colors)) {
      ts = AcquireQuantizeInfo(channels);
      ts->number_colors = 256;
      types_size = QuantizeImage(ts, suffix_len);
      ts = DestroyQuantizeInfo(ts);
    }
    suffix_len->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(suffix_len->colorspace))
      types_size = TransformImageColorspace(suffix_len, sRGBColorspace);
    if (MagickFalse == suffix_len->matte)
      (void)SetImageAlphaChannel(suffix_len, OpaqueAlphaChannel);
    (void)BilevelImageChannel(suffix_len, AlphaChannel,
                              (double)QuantumRange / 2.0);
    ts = AcquireQuantizeInfo(channels);
    types_size = QuantizeImage(ts, suffix_len);
    ts = DestroyQuantizeInfo(ts);
    break;
  }
  case PaletteMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(suffix_len->colorspace))
      types_size = TransformImageColorspace(suffix_len, sRGBColorspace);
    if (MagickFalse == suffix_len->matte)
      (void)SetImageAlphaChannel(suffix_len, OpaqueAlphaChannel);
    ts = AcquireQuantizeInfo(channels);
    ts->colorspace = TransparentColorspace;
    types_size = QuantizeImage(ts, suffix_len);
    ts = DestroyQuantizeInfo(ts);
    break;
  }
  case TrueColorType: {
    if (MagickFalse == IssRGBCompatibleColorspace(suffix_len->colorspace))
      types_size = TransformImageColorspace(suffix_len, sRGBColorspace);
    if (DirectClass != suffix_len->storage_class)
      types_size = SetImageStorageClass(suffix_len, DirectClass);
    suffix_len->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (MagickFalse == IssRGBCompatibleColorspace(suffix_len->colorspace))
      types_size = TransformImageColorspace(suffix_len, sRGBColorspace);
    if (DirectClass != suffix_len->storage_class)
      types_size = SetImageStorageClass(suffix_len, DirectClass);
    if (MagickFalse == suffix_len->matte)
      (void)SetImageAlphaChannel(suffix_len, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (CMYKColorspace != suffix_len->colorspace) {
      if (MagickFalse == IssRGBCompatibleColorspace(suffix_len->colorspace))
        (void)TransformImageColorspace(suffix_len, sRGBColorspace);
      types_size = TransformImageColorspace(suffix_len, CMYKColorspace);
    }
    if (DirectClass != suffix_len->storage_class)
      types_size = SetImageStorageClass(suffix_len, DirectClass);
    suffix_len->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (CMYKColorspace != suffix_len->colorspace) {
      if (MagickFalse == IssRGBCompatibleColorspace(suffix_len->colorspace))
        (void)TransformImageColorspace(suffix_len, sRGBColorspace);
      types_size = TransformImageColorspace(suffix_len, CMYKColorspace);
    }
    if (DirectClass != suffix_len->storage_class)
      types_size = SetImageStorageClass(suffix_len, DirectClass);
    if (MagickFalse == suffix_len->matte)
      (void)SetImageAlphaChannel(suffix_len, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  channels = DestroyImageInfo(channels);
  if (MagickFalse == types_size)
    return (MagickFalse);
  suffix_len->id = id;
  return (MagickTrue);
}