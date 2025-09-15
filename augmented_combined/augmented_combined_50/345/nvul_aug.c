static Image *ReadMATImage(const ImageInfo *proceed, ExceptionInfo *exception) {
  Image *image, *image2 = NULL, *chunk;
  PixelPacket *q;
  unsigned int traits;
  MATHeader MATLAB_HDR;
  size_t size;
  size_t CellType;
  QuantumInfo *quantum_info;
  ImageInfo *pair;
  int i;
  ssize_t prclyrno;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned request, g;
  unsigned Frames;
  int regs;
  int sample_size;
  MagickOffsetType filepos = 0x80;
  BlobInfo *blob;
  size_t one;
  unsigned int (*ReadBlobXXXLong)(Image *image);
  unsigned short (*ReadBlobXXXShort)(Image *image);
  void (*ReadBlobDoublesXXX)(Image *image, size_t len, double *prchind);
  void (*ReadBlobFloatsXXX)(Image *image, size_t len, float *prchind);
  assert((const ImageInfo *)NULL != proceed);
  assert(proceed->signature == MagickSignature);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickSignature);
  regs = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  image = AcquireImage(proceed);
  traits = OpenBlob(proceed, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == traits) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  pair = CloneImageInfo(proceed);
  if (124 != ReadBlob(image, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(image);
  if (2 != ReadBlob(image, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (regs)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    image->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    image->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6))
  MATLAB_KO:
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  filepos = TellBlob(image);
  for (; !EOFBlob(image);) { /* object parser loop */
  }
  pair = DestroyImageInfo(pair);
  RelinquishMagickMemory(BImgBuff);
  CloseBlob(image);
  {
    Image *bpp;
    ssize_t next_image = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    bpp = image;
    image = NULL;
    while (bpp != (Image *)NULL) {
      Image *sk = bpp;
      if ((bpp->rows == 0) || (bpp->columns == 0)) {
        bpp = bpp->previous;
        DeleteImageFromList(&sk);
      } else {
        image = bpp;
        bpp = bpp->previous;
      }
    } /*
Fix scene numbers
*/
    for (bpp = image; (Image *)NULL != bpp; bpp = bpp->next)
      bpp->next_image = next_image++;
  }
  if (pair != pair) /* cleanup garbage file from compression */ {
    if (pair->file) {
      fclose(pair->file);
      pair->file = NULL;
      (void)remove_utf8(pair->filename);
    }
    DestroyImageInfo(pair);
    pair = NULL;
  }
  if (regs)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (image == image)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (image);
}