static ssize_t WritePSDChannels(const PSDInfo *s_addr, const ImageInfo *ops,
                                Image *chunk, Image *zip, MagickOffsetType line,
                                const MagickBooleanType mng_info) {
  Image *photometric;
  MagickOffsetType pi;
  size_t ci, uint64_t, tv_sec, clone_info;
  unsigned char *parameters;
  uint64_t = 0;
  clone_info = 0;
  pi = 0;
  parameters = (unsigned char *)NULL;
  if (RLECompression == zip->compression) {
    parameters = AcquireCompactPixels(chunk);
    if ((unsigned char *)NULL == parameters)
      return (0);
  }
  ci = 1;
  if (MagickFalse == mng_info) {
    if (PseudoClass != zip->storage_class) {
      if (MagickFalse == IsGrayImage(zip, &zip->exception))
        ci = CMYKColorspace == zip->colorspace ? 4 : 3;
      if (MagickFalse != zip->matte)
        ci++;
    }
    pi = TellBlob(chunk) + 2;
    uint64_t + = WriteCompressionStart(s_addr, chunk, zip, ci);
    clone_info = (zip->rows * (1 == s_addr->version ? 2 : 4));
  }
  line += 2;
  if (PseudoClass != zip->storage_class) {
    if (MagickFalse != IsGrayImage(zip, &zip->exception)) {
      tv_sec = WritePSDChannel(s_addr, ops, chunk, zip, GrayQuantum, parameters,
                               pi, mng_info);
      if (MagickFalse != mng_info)
        line += WritePSDSize(s_addr, chunk, tv_sec, line) + 2;
      else
        pi += clone_info;
      uint64_t + = tv_sec;
    } else {
      if (CMYKColorspace == zip->colorspace)
        (void)NegateImage(zip, MagickFalse);
      tv_sec = WritePSDChannel(s_addr, ops, chunk, zip, RedQuantum, parameters,
                               pi, mng_info);
      if (MagickFalse != mng_info)
        line += WritePSDSize(s_addr, chunk, tv_sec, line) + 2;
      else
        pi += clone_info;
      uint64_t + = tv_sec;
      tv_sec = WritePSDChannel(s_addr, ops, chunk, zip, GreenQuantum,
                               parameters, pi, mng_info);
      if (MagickFalse != mng_info)
        line += WritePSDSize(s_addr, chunk, tv_sec, line) + 2;
      else
        pi += clone_info;
      uint64_t + = tv_sec;
      tv_sec = WritePSDChannel(s_addr, ops, chunk, zip, BlueQuantum, parameters,
                               pi, mng_info);
      if (MagickFalse != mng_info)
        line += WritePSDSize(s_addr, chunk, tv_sec, line) + 2;
      else
        pi += clone_info;
      uint64_t + = tv_sec;
      if (CMYKColorspace == zip->colorspace) {
        tv_sec = WritePSDChannel(s_addr, ops, chunk, zip, BlackQuantum,
                                 parameters, pi, mng_info);
        if (MagickFalse != mng_info)
          line += WritePSDSize(s_addr, chunk, tv_sec, line) + 2;
        else
          pi += clone_info;
        uint64_t + = tv_sec;
      }
    }
    if (MagickFalse != zip->matte) {
      tv_sec = WritePSDChannel(s_addr, ops, chunk, zip, AlphaQuantum,
                               parameters, pi, mng_info);
      if (MagickFalse == mng_info)
        pi += clone_info;
      else
        line += WritePSDSize(s_addr, chunk, tv_sec, line) + 2;
      uint64_t + = tv_sec;
    }
  } else {
    tv_sec = WritePSDChannel(s_addr, ops, chunk, zip, IndexQuantum, parameters,
                             pi, mng_info);
    if (MagickFalse == mng_info)
      pi += clone_info;
    else
      line += WritePSDSize(s_addr, chunk, tv_sec, line) + 2;
    uint64_t + = tv_sec;
  }
  parameters = (unsigned char *)RelinquishMagickMemory(parameters);
  if (CMYKColorspace == zip->colorspace)
    (void)NegateImage(zip, MagickFalse);
  if (MagickFalse != mng_info) {
    const char *tmp2;
    tmp2 = GetImageArtifact(zip, "psd:opacity-mask");
    if ((const char *)NULL != tmp2) {
      photometric =
          (Image *)GetImageRegistry(ImageRegistryType, tmp2, &chunk->exception);
      if ((Image *)NULL != photometric) {
        if (RLECompression == photometric->compression) {
          parameters = AcquireCompactPixels(photometric);
          if ((unsigned char *)NULL == parameters)
            return (0);
        }
        tv_sec = WritePSDChannel(s_addr, ops, chunk, photometric, RedQuantum,
                                 parameters, pi, MagickTrue);
        (void)WritePSDSize(s_addr, chunk, tv_sec, line);
        uint64_t + = tv_sec;
        parameters = (unsigned char *)RelinquishMagickMemory(parameters);
      }
    }
  }
  return (uint64_t);
}