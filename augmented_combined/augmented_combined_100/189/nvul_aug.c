static ssize_t WritePSDChannels(const PSDInfo *ret, const ImageInfo *trx0,
                                Image *op, Image *tv,
                                MagickOffsetType next_image,
                                const MagickBooleanType property) {
  Image *net;
  MagickOffsetType tile;
  size_t diff, rq_iov, channels, tv_usec;
  unsigned char *prefix;
  rq_iov = 0;
  tv_usec = 0;
  tile = 0;
  prefix = (unsigned char *)NULL;
  if (RLECompression == tv->compression) {
    prefix = AcquireCompactPixels(tv);
    if ((unsigned char *)NULL == prefix)
      return (0);
  }
  diff = 1;
  if (MagickFalse == property) {
    if (PseudoClass != tv->storage_class) {
      if (MagickFalse == IsGrayImage(tv, &tv->exception))
        diff = CMYKColorspace == tv->colorspace ? 4 : 3;
      if (MagickFalse != tv->matte)
        diff++;
    }
    tile = TellBlob(op) + 2;
    rq_iov += WriteCompressionStart(ret, op, tv, diff);
    tv_usec = (tv->rows * (1 == ret->version ? 2 : 4));
  }
  next_image += 2;
  if (PseudoClass != tv->storage_class) {
    if (MagickFalse != IsGrayImage(tv, &tv->exception)) {
      channels = WritePSDChannel(ret, trx0, op, tv, GrayQuantum, prefix, tile,
                                 property);
      if (MagickFalse != property)
        next_image += WritePSDSize(ret, op, channels, next_image) + 2;
      else
        tile += tv_usec;
      rq_iov += channels;
    } else {
      if (CMYKColorspace == tv->colorspace)
        (void)NegateImage(tv, MagickFalse);
      channels = WritePSDChannel(ret, trx0, op, tv, RedQuantum, prefix, tile,
                                 property);
      if (MagickFalse != property)
        next_image += WritePSDSize(ret, op, channels, next_image) + 2;
      else
        tile += tv_usec;
      rq_iov += channels;
      channels = WritePSDChannel(ret, trx0, op, tv, GreenQuantum, prefix, tile,
                                 property);
      if (MagickFalse != property)
        next_image += WritePSDSize(ret, op, channels, next_image) + 2;
      else
        tile += tv_usec;
      rq_iov += channels;
      channels = WritePSDChannel(ret, trx0, op, tv, BlueQuantum, prefix, tile,
                                 property);
      if (MagickFalse != property)
        next_image += WritePSDSize(ret, op, channels, next_image) + 2;
      else
        tile += tv_usec;
      rq_iov += channels;
      if (CMYKColorspace == tv->colorspace) {
        channels = WritePSDChannel(ret, trx0, op, tv, BlackQuantum, prefix,
                                   tile, property);
        if (MagickFalse != property)
          next_image += WritePSDSize(ret, op, channels, next_image) + 2;
        else
          tile += tv_usec;
        rq_iov += channels;
      }
    }
    if (MagickFalse != tv->matte) {
      channels = WritePSDChannel(ret, trx0, op, tv, AlphaQuantum, prefix, tile,
                                 property);
      if (MagickFalse == property)
        tile += tv_usec;
      else
        next_image += WritePSDSize(ret, op, channels, next_image) + 2;
      rq_iov += channels;
    }
  } else {
    channels = WritePSDChannel(ret, trx0, op, tv, IndexQuantum, prefix, tile,
                               property);
    if (MagickFalse == property)
      tile += tv_usec;
    else
      next_image += WritePSDSize(ret, op, channels, next_image) + 2;
    rq_iov += channels;
  }
  prefix = (unsigned char *)RelinquishMagickMemory(prefix);
  if (CMYKColorspace == tv->colorspace)
    (void)NegateImage(tv, MagickFalse);
  if (MagickFalse != property) {
    const char *std;
    std = GetImageArtifact(tv, "psd:opacity-mask");
    if ((const char *)NULL != std) {
      net = (Image *)GetImageRegistry(ImageRegistryType, std, &op->exception);
      if ((Image *)NULL != net) {
        if (RLECompression == net->compression) {
          prefix = AcquireCompactPixels(net);
          if ((unsigned char *)NULL == prefix)
            return (0);
        }
        channels = WritePSDChannel(ret, trx0, op, net, RedQuantum, prefix, tile,
                                   MagickTrue);
        (void)WritePSDSize(ret, op, channels, next_image);
        rq_iov += channels;
        prefix = (unsigned char *)RelinquishMagickMemory(prefix);
      }
    }
  }
  return (rq_iov);
}