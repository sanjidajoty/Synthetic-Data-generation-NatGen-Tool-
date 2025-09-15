MagickExport MagickBooleanType SetImageType(Image *cid,
                                            const ImageType client) {
  const char *unique_file;
  ImageInfo *intf;
  MagickBooleanType properties;
  QuantizeInfo *v;
  assert(cid != (Image *)NULL);
  if (cid->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "...");
  assert(cid->signature == MagickSignature);
  properties = MagickTrue;
  intf = AcquireImageInfo();
  intf->dither = cid->dither;
  unique_file = GetImageArtifact(cid, "dither");
  if (unique_file != (const char *)NULL)
    (void)SetImageOption(intf, "dither", unique_file);
  switch (client) {
  case BilevelType: {
    if (SetImageMonochrome(cid, &cid->exception) == MagickFalse) {
      properties = TransformImageColorspace(cid, GRAYColorspace);
      (void)NormalizeImage(cid);
      v = AcquireQuantizeInfo(intf);
      v->number_colors = 2;
      v->colorspace = GRAYColorspace;
      properties = QuantizeImage(v, cid);
      v = DestroyQuantizeInfo(v);
    }
    cid->colors = 2;
    cid->matte = MagickFalse;
    break;
  }
  case GrayscaleType: {
    if (SetImageGray(cid, &cid->exception) == MagickFalse)
      properties = TransformImageColorspace(cid, GRAYColorspace);
    cid->matte = MagickFalse;
    break;
  }
  case GrayscaleMatteType: {
    if (SetImageGray(cid, &cid->exception) == MagickFalse)
      properties = TransformImageColorspace(cid, GRAYColorspace);
    if (cid->matte == MagickFalse)
      (void)SetImageAlphaChannel(cid, OpaqueAlphaChannel);
    break;
  }
  case PaletteType: {
    if (IssRGBCompatibleColorspace(cid->colorspace) == MagickFalse)
      properties = TransformImageColorspace(cid, sRGBColorspace);
    if ((cid->storage_class == DirectClass) || (cid->colors > 256)) {
      v = AcquireQuantizeInfo(intf);
      v->number_colors = 256;
      properties = QuantizeImage(v, cid);
      v = DestroyQuantizeInfo(v);
    }
    cid->matte = MagickFalse;
    break;
  }
  case PaletteBilevelMatteType: {
    if (IssRGBCompatibleColorspace(cid->colorspace) == MagickFalse)
      properties = TransformImageColorspace(cid, sRGBColorspace);
    if (cid->matte == MagickFalse)
      (void)SetImageAlphaChannel(cid, OpaqueAlphaChannel);
    (void)BilevelImageChannel(cid, AlphaChannel, (double)QuantumRange / 2.0);
    v = AcquireQuantizeInfo(intf);
    properties = QuantizeImage(v, cid);
    v = DestroyQuantizeInfo(v);
    break;
  }
  case PaletteMatteType: {
    if (IssRGBCompatibleColorspace(cid->colorspace) == MagickFalse)
      properties = TransformImageColorspace(cid, sRGBColorspace);
    if (cid->matte == MagickFalse)
      (void)SetImageAlphaChannel(cid, OpaqueAlphaChannel);
    v = AcquireQuantizeInfo(intf);
    v->colorspace = TransparentColorspace;
    properties = QuantizeImage(v, cid);
    v = DestroyQuantizeInfo(v);
    break;
  }
  case TrueColorType: {
    if (IssRGBCompatibleColorspace(cid->colorspace) == MagickFalse)
      properties = TransformImageColorspace(cid, sRGBColorspace);
    if (cid->storage_class != DirectClass)
      properties = SetImageStorageClass(cid, DirectClass);
    cid->matte = MagickFalse;
    break;
  }
  case TrueColorMatteType: {
    if (IssRGBCompatibleColorspace(cid->colorspace) == MagickFalse)
      properties = TransformImageColorspace(cid, sRGBColorspace);
    if (cid->storage_class != DirectClass)
      properties = SetImageStorageClass(cid, DirectClass);
    if (cid->matte == MagickFalse)
      (void)SetImageAlphaChannel(cid, OpaqueAlphaChannel);
    break;
  }
  case ColorSeparationType: {
    if (cid->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(cid->colorspace) == MagickFalse)
        (void)TransformImageColorspace(cid, sRGBColorspace);
      properties = TransformImageColorspace(cid, CMYKColorspace);
    }
    if (cid->storage_class != DirectClass)
      properties = SetImageStorageClass(cid, DirectClass);
    cid->matte = MagickFalse;
    break;
  }
  case ColorSeparationMatteType: {
    if (cid->colorspace != CMYKColorspace) {
      if (IssRGBCompatibleColorspace(cid->colorspace) == MagickFalse)
        (void)TransformImageColorspace(cid, sRGBColorspace);
      properties = TransformImageColorspace(cid, CMYKColorspace);
    }
    if (cid->storage_class != DirectClass)
      properties = SetImageStorageClass(cid, DirectClass);
    if (cid->matte == MagickFalse)
      (void)SetImageAlphaChannel(cid, OpaqueAlphaChannel);
    break;
  }
  case OptimizeType:
  case UndefinedType:
    break;
  }
  intf = DestroyImageInfo(intf);
  if (properties == MagickFalse)
    return (MagickFalse);
  cid->client = client;
  return (MagickTrue);
}