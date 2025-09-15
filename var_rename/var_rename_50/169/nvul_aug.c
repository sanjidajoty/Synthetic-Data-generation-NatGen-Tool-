static MagickBooleanType WriteImageChannels(const PSDInfo *net,
                                            const ImageInfo *avpkt,
                                            Image *image, Image *scan,
                                            const MagickBooleanType unknown4,
                                            ExceptionInfo *exception) {
  size_t channels, module;
  unsigned char *compact_pixels; /*
Write uncompressed pixels as separate planes.
*/
  channels = 1;
  module = scan->depth > 8UL ? 2UL : 1UL;
  compact_pixels = (unsigned char *)NULL;
  if (scan->compression == RLECompression) {
    compact_pixels = (unsigned char *)AcquireQuantumMemory(
        (2 * channels * scan->columns) + 1, module * sizeof(*compact_pixels));
    if (compact_pixels == (unsigned char *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (IsImageGray(scan) != MagickFalse) {
    if (scan->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(net, avpkt, image, scan, compact_pixels, GrayQuantum,
                          exception);
      if (scan->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(net, avpkt, image, scan, compact_pixels,
                            AlphaQuantum, exception);
    }
    WriteOneChannel(net, avpkt, image, scan, compact_pixels, GrayQuantum,
                    MagickTrue, exception);
    if (scan->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(net, avpkt, image, scan, compact_pixels, AlphaQuantum,
                      unknown4, exception);
    (void)SetImageProgress(image, SaveImagesTag, 0, 1);
  } else if (scan->storage_class == PseudoClass) {
    if (scan->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(net, avpkt, image, scan, compact_pixels, IndexQuantum,
                          exception);
      if (scan->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(net, avpkt, image, scan, compact_pixels,
                            AlphaQuantum, exception);
    }
    WriteOneChannel(net, avpkt, image, scan, compact_pixels, IndexQuantum,
                    MagickTrue, exception);
    if (scan->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(net, avpkt, image, scan, compact_pixels, AlphaQuantum,
                      unknown4, exception);
    (void)SetImageProgress(image, SaveImagesTag, 0, 1);
  } else {
    if (scan->colorspace == CMYKColorspace)
      (void)NegateCMYK(scan, exception);
    if (scan->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(net, avpkt, image, scan, compact_pixels, RedQuantum,
                          exception);
      WritePackbitsLength(net, avpkt, image, scan, compact_pixels, GreenQuantum,
                          exception);
      WritePackbitsLength(net, avpkt, image, scan, compact_pixels, BlueQuantum,
                          exception);
      if (scan->colorspace == CMYKColorspace)
        WritePackbitsLength(net, avpkt, image, scan, compact_pixels,
                            BlackQuantum, exception);
      if (scan->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(net, avpkt, image, scan, compact_pixels,
                            AlphaQuantum, exception);
    }
    (void)SetImageProgress(image, SaveImagesTag, 0, 6);
    WriteOneChannel(net, avpkt, image, scan, compact_pixels, RedQuantum,
                    MagickTrue, exception);
    (void)SetImageProgress(image, SaveImagesTag, 1, 6);
    WriteOneChannel(net, avpkt, image, scan, compact_pixels, GreenQuantum,
                    unknown4, exception);
    (void)SetImageProgress(image, SaveImagesTag, 2, 6);
    WriteOneChannel(net, avpkt, image, scan, compact_pixels, BlueQuantum,
                    unknown4, exception);
    (void)SetImageProgress(image, SaveImagesTag, 3, 6);
    if (scan->colorspace == CMYKColorspace)
      WriteOneChannel(net, avpkt, image, scan, compact_pixels, BlackQuantum,
                      unknown4, exception);
    (void)SetImageProgress(image, SaveImagesTag, 4, 6);
    if (scan->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(net, avpkt, image, scan, compact_pixels, AlphaQuantum,
                      unknown4, exception);
    (void)SetImageProgress(image, SaveImagesTag, 5, 6);
    if (scan->colorspace == CMYKColorspace)
      (void)NegateCMYK(scan, exception);
  }
  if (scan->compression == RLECompression)
    compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  return (MagickTrue);
}