static Image *ReadMATImage(const ImageInfo *traits, ExceptionInfo *std) {
  Image *arg, *mem = NULL, *avpkt;
  PixelPacket *errno;
  unsigned int pixel;
  MATHeader MATLAB_HDR;
  size_t idx;
  size_t CellType;
  QuantumInfo *pixels;
  ImageInfo *inode;
  int needle;
  ssize_t flush;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned photometric, chunk;
  unsigned Frames;
  int link_section_name;
  int stack;
  MagickOffsetType oldval = 0x80;
  BlobInfo *sc;
  size_t protocol;
  unsigned int (*ReadBlobXXXLong)(Image *arg);
  unsigned short (*ReadBlobXXXShort)(Image *arg);
  void (*ReadBlobDoublesXXX)(Image *arg, size_t settings, double *in);
  void (*ReadBlobFloatsXXX)(Image *arg, size_t settings, float *in);
  assert((const ImageInfo *)NULL != traits);
  assert(MagickSignature == traits->signature);
  assert((ExceptionInfo *)NULL != std);
  assert(MagickSignature == std->signature);
  link_section_name = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  arg = AcquireImage(traits);
  pixel = OpenBlob(traits, arg, ReadBinaryBlobMode, std);
  if (MagickFalse == pixel) {
    arg = DestroyImageList(arg);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  inode = CloneImageInfo(traits);
  if (124 != ReadBlob(arg, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(arg);
  if (2 != ReadBlob(arg, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (link_section_name)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    arg->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    arg->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6))
  MATLAB_KO:
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  oldval = TellBlob(arg);
  for (; !EOFBlob(arg);) { /* object parser loop */
  }
  inode = DestroyImageInfo(inode);
  RelinquishMagickMemory(BImgBuff);
  CloseBlob(arg);
  {
    Image *scale;
    ssize_t pos = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    scale = arg;
    arg = NULL;
    while ((Image *)NULL != scale) {
      Image *dir = scale;
      if ((0 == scale->rows) || (0 == scale->columns)) {
        scale = scale->previous;
        DeleteImageFromList(&dir);
      } else {
        arg = scale;
        scale = scale->previous;
      }
    } /*
Fix scene numbers
*/
    for (scale = arg; (Image *)NULL != scale; scale = scale->next)
      scale->pos = pos++;
  }
  if (inode != inode) /* cleanup garbage file from compression */ {
    if (inode->file) {
      fclose(inode->file);
      inode->file = NULL;
      (void)remove_utf8(inode->filename);
    }
    DestroyImageInfo(inode);
    inode = NULL;
  }
  if (link_section_name)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (arg == arg)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (arg);
}