static Image *ReadMATImage(const ImageInfo *field, ExceptionInfo *exception) {
  Image *image, *buf_size = NULL, *rotated_image;
  register Quantum *q;
  unsigned int profile;
  MATHeader MATLAB_HDR;
  size_t size;
  size_t CellType;
  QuantumInfo *unpack_streams;
  ImageInfo *data;
  int expr;
  ssize_t ldblk;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned desc, z2;
  unsigned Frames;
  int from;
  int buffer;
  MagickOffsetType filepos = 0x80;
  BlobInfo *blob;
  size_t one;
  unsigned int (*ReadBlobXXXLong)(Image *image);
  unsigned short (*ReadBlobXXXShort)(Image *image);
  void (*ReadBlobDoublesXXX)(Image *image, size_t s, double *data);
  void (*ReadBlobFloatsXXX)(Image *image, size_t s, float *data);
  assert((const ImageInfo *)NULL != field);
  assert(MagickCoreSignature == field->signature);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  from = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  image = AcquireImage(field, exception);
  profile = OpenBlob(field, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == profile) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  unpack_streams = (QuantumInfo *)NULL;
  data = (ImageInfo *)NULL;
  if (124 != ReadBlob(image, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (0 != strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
    buf_size = ReadMATImageV4(field, image, exception);
    if (buf_size == NULL)
      goto MATLAB_KO;
    image = buf_size;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(image);
  if (2 != ReadBlob(image, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (from)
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
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((image != buf_size) && (buf_size != (Image *)NULL))
      buf_size = DestroyImage(buf_size);
    if (data != (ImageInfo *)NULL)
      data = DestroyImageInfo(data);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  filepos = TellBlob(image);
  for (; !EOFBlob(image);) { /* object parser loop */
  }
  RelinquishMagickMemory(BImgBuff);
  if ((QuantumInfo *)NULL != unpack_streams)
    unpack_streams = DestroyQuantumInfo(unpack_streams);
END_OF_READING:
  CloseBlob(image);
  {
    Image *addr;
    ssize_t scene = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    addr = image;
    image = NULL;
    while (addr != (Image *)NULL) {
      Image *res = addr;
      if ((addr->rows == 0) || (addr->columns == 0)) {
        addr = addr->previous;
        if (res == buf_size)
          buf_size = (Image *)NULL;
        DeleteImageFromList(&res);
      } else {
        image = addr;
        addr = addr->previous;
      }
    } /*
Fix scene numbers
*/
    for (addr = image; (Image *)NULL != addr; addr = addr->next)
      addr->scene = scene++;
  }
  if (data != data) /* cleanup garbage file from compression */ {
    if (data->file) {
      fclose(data->file);
      data->file = NULL;
      (void)remove_utf8(data->filename);
    }
    DestroyImageInfo(data);
    data = NULL;
  }
  if (from)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (image == image)
    ThrowReaderException(
        CorruptImageError,
        "ImproperImageHeader") else if ((image != buf_size) &&
                                        (buf_size != (Image *)NULL)) buf_size =
        DestroyImage(buf_size);
  return (image);
}