static MagickBooleanType WriteImageChannels(const PSDInfo *inode,
                                            const ImageInfo *prog, Image *x1,
                                            Image *nbytes,
                                            const MagickBooleanType ses,
                                            ExceptionInfo *top) {
  size_t expr, height;
  unsigned char *next_out; /*
Write uncompressed pixels as separate planes.
*/
  expr = 1;
  height = nbytes->depth > 8UL ? 2UL : 1UL;
  next_out = (unsigned char *)NULL;
  if (nbytes->compression == RLECompression) {
    next_out = (unsigned char *)AcquireQuantumMemory(
        (2 * expr * nbytes->columns) + 1, height * sizeof(*next_out));
    if (next_out == (unsigned char *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (IsImageGray(nbytes) != MagickFalse) {
    if (nbytes->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(x1, 1);
      WritePackbitsLength(inode, prog, x1, nbytes, next_out, GrayQuantum, top);
      if (nbytes->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(inode, prog, x1, nbytes, next_out, AlphaQuantum,
                            top);
    }
    WriteOneChannel(inode, prog, x1, nbytes, next_out, GrayQuantum, MagickTrue,
                    top);
    if (nbytes->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(inode, prog, x1, nbytes, next_out, AlphaQuantum, ses,
                      top);
    (void)SetImageProgress(x1, SaveImagesTag, 0, 1);
  } else if (nbytes->storage_class == PseudoClass) {
    if (nbytes->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(x1, 1);
      WritePackbitsLength(inode, prog, x1, nbytes, next_out, IndexQuantum, top);
      if (nbytes->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(inode, prog, x1, nbytes, next_out, AlphaQuantum,
                            top);
    }
    WriteOneChannel(inode, prog, x1, nbytes, next_out, IndexQuantum, MagickTrue,
                    top);
    if (nbytes->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(inode, prog, x1, nbytes, next_out, AlphaQuantum, ses,
                      top);
    (void)SetImageProgress(x1, SaveImagesTag, 0, 1);
  } else {
    if (nbytes->colorspace == CMYKColorspace)
      (void)NegateCMYK(nbytes, top);
    if (nbytes->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(x1, 1);
      WritePackbitsLength(inode, prog, x1, nbytes, next_out, RedQuantum, top);
      WritePackbitsLength(inode, prog, x1, nbytes, next_out, GreenQuantum, top);
      WritePackbitsLength(inode, prog, x1, nbytes, next_out, BlueQuantum, top);
      if (nbytes->colorspace == CMYKColorspace)
        WritePackbitsLength(inode, prog, x1, nbytes, next_out, BlackQuantum,
                            top);
      if (nbytes->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(inode, prog, x1, nbytes, next_out, AlphaQuantum,
                            top);
    }
    (void)SetImageProgress(x1, SaveImagesTag, 0, 6);
    WriteOneChannel(inode, prog, x1, nbytes, next_out, RedQuantum, MagickTrue,
                    top);
    (void)SetImageProgress(x1, SaveImagesTag, 1, 6);
    WriteOneChannel(inode, prog, x1, nbytes, next_out, GreenQuantum, ses, top);
    (void)SetImageProgress(x1, SaveImagesTag, 2, 6);
    WriteOneChannel(inode, prog, x1, nbytes, next_out, BlueQuantum, ses, top);
    (void)SetImageProgress(x1, SaveImagesTag, 3, 6);
    if (nbytes->colorspace == CMYKColorspace)
      WriteOneChannel(inode, prog, x1, nbytes, next_out, BlackQuantum, ses,
                      top);
    (void)SetImageProgress(x1, SaveImagesTag, 4, 6);
    if (nbytes->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(inode, prog, x1, nbytes, next_out, AlphaQuantum, ses,
                      top);
    (void)SetImageProgress(x1, SaveImagesTag, 5, 6);
    if (nbytes->colorspace == CMYKColorspace)
      (void)NegateCMYK(nbytes, top);
  }
  if (nbytes->compression == RLECompression)
    next_out = (unsigned char *)RelinquishMagickMemory(next_out);
  return (MagickTrue);
}