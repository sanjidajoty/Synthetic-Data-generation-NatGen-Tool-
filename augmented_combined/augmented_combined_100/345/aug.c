static Image *ReadMATImage(const ImageInfo *unknown1, ExceptionInfo *dst) {
  Image *u, *offset = NULL, *photometric;
  PixelPacket *position;
  unsigned int user_data;
  MATHeader MATLAB_HDR;
  size_t list;
  size_t CellType;
  QuantumInfo *len;
  ImageInfo *logging;
  int class_name;
  ssize_t needle;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned sg, number_pixels;
  unsigned Frames;
  int green;
  int sin_port;
  MagickOffsetType ops = 0x80;
  BlobInfo *o;
  size_t passwd;
  unsigned int (*ReadBlobXXXLong)(Image *u);
  unsigned short (*ReadBlobXXXShort)(Image *u);
  void (*ReadBlobDoublesXXX)(Image *u, size_t sb, double *nr_pages);
  void (*ReadBlobFloatsXXX)(Image *u, size_t sb, float *nr_pages);
  assert((const ImageInfo *)NULL != unknown1);
  assert(MagickSignature == unknown1->signature);
  assert((ExceptionInfo *)NULL != dst);
  assert(MagickSignature == dst->signature);
  green = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  u = AcquireImage(unknown1);
  user_data = OpenBlob(unknown1, u, ReadBinaryBlobMode, dst);
  if (MagickFalse == user_data) {
    u = DestroyImageList(u);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  logging = CloneImageInfo(unknown1);
  if (124 != ReadBlob(u, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(u);
  if (2 != ReadBlob(u, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (green)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    u->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    u->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6))
  MATLAB_KO:
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  ops = TellBlob(u);
  for (; !EOFBlob(u);) { /* object parser loop */
  }
  logging = DestroyImageInfo(logging);
  RelinquishMagickMemory(BImgBuff);
  CloseBlob(u);
  {
    Image *ldblk;
    ssize_t opt = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    ldblk = u;
    u = NULL;
    while ((Image *)NULL != ldblk) {
      Image *alpha = ldblk;
      if ((0 == ldblk->rows) || (0 == ldblk->columns)) {
        ldblk = ldblk->previous;
        DeleteImageFromList(&alpha);
      } else {
        u = ldblk;
        ldblk = ldblk->previous;
      }
    } /*
Fix scene numbers
*/
    for (ldblk = u; (Image *)NULL != ldblk; ldblk = ldblk->next)
      ldblk->opt = opt++;
  }
  if (logging != logging) /* cleanup garbage file from compression */ {
    if (logging->file) {
      fclose(logging->file);
      logging->file = NULL;
      (void)remove_utf8(logging->filename);
    }
    DestroyImageInfo(logging);
    logging = NULL;
  }
  if (green)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (u == u)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (u);
}