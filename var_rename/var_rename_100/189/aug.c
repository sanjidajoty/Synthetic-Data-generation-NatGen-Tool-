static ssize_t WritePSDChannels(const PSDInfo *substrs, const ImageInfo *msg,
                                Image *byte, Image *attr, MagickOffsetType pb,
                                const MagickBooleanType namelen) {
  Image *runes;
  MagickOffsetType ret;
  size_t map, resp, im, sbuf;
  unsigned char *tmp;
  resp = 0;
  sbuf = 0;
  ret = 0;
  tmp = (unsigned char *)NULL;
  if (attr->compression == RLECompression) {
    tmp = AcquireCompactPixels(byte);
    if (tmp == (unsigned char *)NULL)
      return (0);
  }
  map = 1;
  if (namelen == MagickFalse) {
    if (attr->storage_class != PseudoClass) {
      if (IsGrayImage(attr, &attr->exception) == MagickFalse)
        map = attr->colorspace == CMYKColorspace ? 4 : 3;
      if (attr->matte != MagickFalse)
        map++;
    }
    ret = TellBlob(byte) + 2;
    resp += WriteCompressionStart(substrs, byte, attr, map);
    sbuf = (attr->rows * (substrs->version == 1 ? 2 : 4));
  }
  pb += 2;
  if (attr->storage_class == PseudoClass) {
    im = WritePSDChannel(substrs, msg, byte, attr, IndexQuantum, tmp, ret,
                         namelen);
    if (namelen != MagickFalse)
      pb += WritePSDSize(substrs, byte, im, pb) + 2;
    else
      ret += sbuf;
    resp += im;
  } else {
    if (IsGrayImage(attr, &attr->exception) != MagickFalse) {
      im = WritePSDChannel(substrs, msg, byte, attr, GrayQuantum, tmp, ret,
                           namelen);
      if (namelen != MagickFalse)
        pb += WritePSDSize(substrs, byte, im, pb) + 2;
      else
        ret += sbuf;
      resp += im;
    } else {
      if (attr->colorspace == CMYKColorspace)
        (void)NegateImage(attr, MagickFalse);
      im = WritePSDChannel(substrs, msg, byte, attr, RedQuantum, tmp, ret,
                           namelen);
      if (namelen != MagickFalse)
        pb += WritePSDSize(substrs, byte, im, pb) + 2;
      else
        ret += sbuf;
      resp += im;
      im = WritePSDChannel(substrs, msg, byte, attr, GreenQuantum, tmp, ret,
                           namelen);
      if (namelen != MagickFalse)
        pb += WritePSDSize(substrs, byte, im, pb) + 2;
      else
        ret += sbuf;
      resp += im;
      im = WritePSDChannel(substrs, msg, byte, attr, BlueQuantum, tmp, ret,
                           namelen);
      if (namelen != MagickFalse)
        pb += WritePSDSize(substrs, byte, im, pb) + 2;
      else
        ret += sbuf;
      resp += im;
      if (attr->colorspace == CMYKColorspace) {
        im = WritePSDChannel(substrs, msg, byte, attr, BlackQuantum, tmp, ret,
                             namelen);
        if (namelen != MagickFalse)
          pb += WritePSDSize(substrs, byte, im, pb) + 2;
        else
          ret += sbuf;
        resp += im;
      }
    }
    if (attr->matte != MagickFalse) {
      im = WritePSDChannel(substrs, msg, byte, attr, AlphaQuantum, tmp, ret,
                           namelen);
      if (namelen != MagickFalse)
        pb += WritePSDSize(substrs, byte, im, pb) + 2;
      else
        ret += sbuf;
      resp += im;
    }
  }
  tmp = (unsigned char *)RelinquishMagickMemory(tmp);
  if (attr->colorspace == CMYKColorspace)
    (void)NegateImage(attr, MagickFalse);
  if (namelen != MagickFalse) {
    const char *parent;
    parent = GetImageArtifact(attr, "psd:opacity-mask");
    if (parent != (const char *)NULL) {
      runes = (Image *)GetImageRegistry(ImageRegistryType, parent,
                                        &byte->exception);
      if (runes != (Image *)NULL) {
        if (runes->compression == RLECompression) {
          tmp = AcquireCompactPixels(runes);
          if (tmp == (unsigned char *)NULL)
            return (0);
        }
        im = WritePSDChannel(substrs, msg, byte, runes, RedQuantum, tmp, ret,
                             MagickTrue);
        (void)WritePSDSize(substrs, byte, im, pb);
        resp += im;
        tmp = (unsigned char *)RelinquishMagickMemory(tmp);
      }
    }
  }
  return (resp);
}