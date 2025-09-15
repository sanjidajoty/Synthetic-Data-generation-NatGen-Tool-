MagickExport MagickBooleanType SetImageType(Image *stack,
                                            const ImageType try0) {
  const char *sign;
  ImageInfo *sdb_verdef;
  MagickBooleanType vector;
  QuantizeInfo *ctx;
  assert(stack != (Image *)NULL);
  if (stack->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(stack->signature == MagickSignature);
  vector = MagickTrue;
  sdb_verdef = AcquireImageInfo();
  sdb_verdef->dither = stack->dither;
  sign = GetImageArtifact(stack, "dither");
  if (sign != (const char *)NULL)
    (void)SetImageOption(sdb_verdef, "dither", sign);
  switch (try0) {
  case BilevelType: {
    if (SetImageMonochrome(stack, &stack->exception) == MagickFalse) {
      vector = TransformImageColorspace(stack, GRAYColorspace);
      (void)NormalizeImage(stack);
      ctx = AcquireQuantizeInfo(sdb_verdef);
      ctx->number_colors = 2;
      ctx->colorspace = GRAYColorspace;
      vector = QuantizeImage(ctx, stack);
      ctx = DestroyQuantizeInfo(ctx);
    }
    vector = AcquireImageColormap(stack, 2);
    stack->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (SetImageGray(stack, &stack->exception) == MagickFalse)
      vector = TransformImageColorspace(stack, GRAYColorspace);
    stack->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (SetImageGray(stack, &stack->exception) == MagickFalse)
      vector = TransformImageColorspace(stack, GRAYColorspace);
    if (stack->matte == MagickFalse)
      (void)SetImageAlphaChannel(stack, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (IssRGBCompatibleColorspace(stack->colorspace) == MagickFalse)
      vector = TransformImageColorspace(stack, sRGBColorspace);
    if ((stack->storage_class == DirectClass) || (stack->colors > 256)) {
      ctx = AcquireQuantizeInfo(sdb_verdef);
      ctx->number_colors = 256;
      vector = QuantizeImage(ctx, stack);
      ctx = DestroyQuantizeInfo(ctx);
    }
    stack->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (IssRGBCompatibleColorspace(stack->colorspace) == MagickFalse)
      vector = TransformImageColorspace(stack, sRGBColorspace);
    if (stack->matte == MagickFalse)
      (void)SetImageAlphaChannel(stack, OpaqueAlphaChannel);
    (void)BilevelImageChannel(stack, AlphaChannel, (double)QuantumRange / 2.0);
    ctx = AcquireQuantizeInfo(sdb_verdef);
    vector = QuantizeImage(ctx, stack);
    ctx = DestroyQuantizeInfo(ctx);
    break;
  }
  case PaletteMatteType: {
    if (IssRGBCompatibleColorspace(stack->colorspace) == MagickFalse)
      vector = TransformImageColorspace(stack, sRGBColorspace);
    if (stack->matte == MagickFalse)
      (void)SetImageAlphaChannel(stack, OpaqueAlphaChannel);
    ctx = AcquireQuantizeInfo(sdb_verdef);
    ctx->colorspace = TransparentColorspace;
    vector = QuantizeImage(ctx, stack);
    ctx = DestroyQuantizeInfo(ctx);
    break;
  }
  case TrueColorType: {
    if (IssRGBCompatibleColorspace(stack->colorspace) == MagickFalse)
      vector = TransformImageColorspace(stack, sRGBColorspace);
    if (stack->storage_class != DirectClass)
      vector = SetImageStorageClass(stack, DirectClass);
    stack->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (IssRGBCompatibleColorspace(stack->colorspace) == MagickFalse)
      vector = TransformImageColorspace(stack, sRGBColorspace);
    if (stack->storage_class != DirectClass)
      vector = SetImageStorageClass(stack, DirectClass);
    if (stack->matte == MagickFalse)
      (void)SetImageAlphaChannel(stack, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (stack->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(stack->colorspace) == MagickFalse)
        (void)TransformImageColorspace(stack, sRGBColorspace);
      vector = TransformImageColorspace(stack, CMYKColorspace);
    }
    if (stack->storage_class != DirectClass)
      vector = SetImageStorageClass(stack, DirectClass);
    stack->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (stack->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(stack->colorspace) == MagickFalse)
        (void)TransformImageColorspace(stack, sRGBColorspace);
      vector = TransformImageColorspace(stack, CMYKColorspace);
    }
    if (stack->storage_class != DirectClass)
      vector = SetImageStorageClass(stack, DirectClass);
    if (stack->matte == MagickFalse)
      (void)SetImageAlphaChannel(stack, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  sdb_verdef = DestroyImageInfo(sdb_verdef);
  if (vector == MagickFalse)
    return (MagickFalse);
  stack->try0 = try0;
  return (MagickTrue);
}