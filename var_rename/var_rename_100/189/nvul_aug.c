static ssize_t WritePSDChannels(const PSDInfo *first, const ImageInfo *one,
                                Image *im, Image *e_shnum,
                                MagickOffsetType pixel,
                                const MagickBooleanType image) {
  Image *o;
  MagickOffsetType d;
  size_t tag_value, success, exception, ns;
  unsigned char *images;
  success = 0;
  ns = 0;
  d = 0;
  images = (unsigned char *)NULL;
  if (e_shnum->compression == RLECompression) {
    images = AcquireCompactPixels(e_shnum);
    if (images == (unsigned char *)NULL)
      return (0);
  }
  tag_value = 1;
  if (image == MagickFalse) {
    if (e_shnum->storage_class != PseudoClass) {
      if (IsGrayImage(e_shnum, &e_shnum->exception) == MagickFalse)
        tag_value = e_shnum->colorspace == CMYKColorspace ? 4 : 3;
      if (e_shnum->matte != MagickFalse)
        tag_value++;
    }
    d = TellBlob(im) + 2;
    success += WriteCompressionStart(first, im, e_shnum, tag_value);
    ns = (e_shnum->rows * (first->version == 1 ? 2 : 4));
  }
  pixel += 2;
  if (e_shnum->storage_class == PseudoClass) {
    exception = WritePSDChannel(first, one, im, e_shnum, IndexQuantum, images,
                                d, image);
    if (image != MagickFalse)
      pixel += WritePSDSize(first, im, exception, pixel) + 2;
    else
      d += ns;
    success += exception;
  } else {
    if (IsGrayImage(e_shnum, &e_shnum->exception) != MagickFalse) {
      exception = WritePSDChannel(first, one, im, e_shnum, GrayQuantum, images,
                                  d, image);
      if (image != MagickFalse)
        pixel += WritePSDSize(first, im, exception, pixel) + 2;
      else
        d += ns;
      success += exception;
    } else {
      if (e_shnum->colorspace == CMYKColorspace)
        (void)NegateImage(e_shnum, MagickFalse);
      exception = WritePSDChannel(first, one, im, e_shnum, RedQuantum, images,
                                  d, image);
      if (image != MagickFalse)
        pixel += WritePSDSize(first, im, exception, pixel) + 2;
      else
        d += ns;
      success += exception;
      exception = WritePSDChannel(first, one, im, e_shnum, GreenQuantum, images,
                                  d, image);
      if (image != MagickFalse)
        pixel += WritePSDSize(first, im, exception, pixel) + 2;
      else
        d += ns;
      success += exception;
      exception = WritePSDChannel(first, one, im, e_shnum, BlueQuantum, images,
                                  d, image);
      if (image != MagickFalse)
        pixel += WritePSDSize(first, im, exception, pixel) + 2;
      else
        d += ns;
      success += exception;
      if (e_shnum->colorspace == CMYKColorspace) {
        exception = WritePSDChannel(first, one, im, e_shnum, BlackQuantum,
                                    images, d, image);
        if (image != MagickFalse)
          pixel += WritePSDSize(first, im, exception, pixel) + 2;
        else
          d += ns;
        success += exception;
      }
    }
    if (e_shnum->matte != MagickFalse) {
      exception = WritePSDChannel(first, one, im, e_shnum, AlphaQuantum, images,
                                  d, image);
      if (image != MagickFalse)
        pixel += WritePSDSize(first, im, exception, pixel) + 2;
      else
        d += ns;
      success += exception;
    }
  }
  images = (unsigned char *)RelinquishMagickMemory(images);
  if (e_shnum->colorspace == CMYKColorspace)
    (void)NegateImage(e_shnum, MagickFalse);
  if (image != MagickFalse) {
    const char *l;
    l = GetImageArtifact(e_shnum, "psd:opacity-mask");
    if (l != (const char *)NULL) {
      o = (Image *)GetImageRegistry(ImageRegistryType, l, &im->exception);
      if (o != (Image *)NULL) {
        if (o->compression == RLECompression) {
          images = AcquireCompactPixels(o);
          if (images == (unsigned char *)NULL)
            return (0);
        }
        exception = WritePSDChannel(first, one, im, o, RedQuantum, images, d,
                                    MagickTrue);
        (void)WritePSDSize(first, im, exception, pixel);
        success += exception;
        images = (unsigned char *)RelinquishMagickMemory(images);
      }
    }
  }
  return (success);
}