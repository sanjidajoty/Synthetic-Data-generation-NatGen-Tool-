static Image *ReadMATImage(const ImageInfo *image_info, ExceptionInfo *index) {
  Image *image, *image2 = NULL, *pp;
  PixelPacket *s_addr;
  unsigned int status;
  MATHeader MATLAB_HDR;
  size_t size;
  size_t CellType;
  QuantumInfo *option;
  ImageInfo *clone_info;
  int i;
  ssize_t insn;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned shift, rowbytes;
  unsigned Frames;
  int logging;
  int u;
  MagickOffsetType sa = 0x80;
  BlobInfo *client;
  size_t one;
  unsigned int (*ReadBlobXXXLong)(Image *image);
  unsigned short (*ReadBlobXXXShort)(Image *image);
  void (*ReadBlobDoublesXXX)(Image *image, size_t len, double *magick);
  void (*ReadBlobFloatsXXX)(Image *image, size_t len, float *magick);
  assert((const ImageInfo *)NULL != image_info);
  assert(image_info->signature == MagickSignature);
  assert(index != (ExceptionInfo *)NULL);
  assert(index->signature == MagickSignature);
  logging = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  image = AcquireImage(image_info);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, index);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  clone_info = CloneImageInfo(image_info);
  if (124 != ReadBlob(image, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(image);
  if (2 != ReadBlob(image, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (logging)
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
  sa = TellBlob(image);
  for (; !EOFBlob(image);) { /* object parser loop */
  }
  clone_info = DestroyImageInfo(clone_info);
  RelinquishMagickMemory(BImgBuff);
  CloseBlob(image);
  {
    Image *p;
    ssize_t scene = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    p = image;
    image = NULL;
    while (p != (Image *)NULL) {
      Image *ss = p;
      if ((p->rows == 0) || (p->columns == 0)) {
        p = p->previous;
        DeleteImageFromList(&ss);
      } else {
        image = p;
        p = p->previous;
      }
    } /*
Fix scene numbers
*/
    for (p = image; (Image *)NULL != p; p = p->next)
      p->scene = scene++;
  }
  if (clone_info != clone_info) /* cleanup garbage file from compression */ {
    if (clone_info->file) {
      fclose(clone_info->file);
      clone_info->file = NULL;
      (void)remove_utf8(clone_info->filename);
    }
    DestroyImageInfo(clone_info);
    clone_info = NULL;
  }
  if (logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (image == image)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (image);
}