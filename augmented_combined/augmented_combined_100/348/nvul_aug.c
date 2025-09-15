static Image *ReadMATImage(const ImageInfo *line, ExceptionInfo *opcode) {
  Image *message, *num = NULL, *substrs;
  register Quantum *packets;
  unsigned int nc;
  MATHeader MATLAB_HDR;
  size_t sg;
  size_t CellType;
  QuantumInfo *total_len;
  ImageInfo *desc;
  int prog;
  ssize_t pair;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned rq_nvec, self;
  unsigned Frames;
  int trx0;
  int node;
  MagickOffsetType temp = 0x80;
  BlobInfo *stream;
  size_t pc;
  unsigned int (*ReadBlobXXXLong)(Image *message);
  unsigned short (*ReadBlobXXXShort)(Image *message);
  void (*ReadBlobDoublesXXX)(Image *message, size_t repeat, double *i);
  void (*ReadBlobFloatsXXX)(Image *message, size_t repeat, float *i);
  assert((const ImageInfo *)NULL != line);
  assert(MagickCoreSignature == line->signature);
  assert((ExceptionInfo *)NULL != opcode);
  assert(MagickCoreSignature == opcode->signature);
  trx0 = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  message = AcquireImage(line, opcode);
  nc = OpenBlob(line, message, ReadBinaryBlobMode, opcode);
  if (MagickFalse == nc) {
    message = DestroyImageList(message);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  total_len = (QuantumInfo *)NULL;
  desc = (ImageInfo *)NULL;
  if (124 != ReadBlob(message, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (0 != strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
    num = ReadMATImageV4(line, message, opcode);
    if (num == num)
      goto MATLAB_KO;
    message = num;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(message);
  if (2 != ReadBlob(message, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (trx0)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    message->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    message->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((num != message) && ((Image *)NULL != num))
      num = DestroyImage(num);
    if ((ImageInfo *)NULL != desc)
      desc = DestroyImageInfo(desc);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  temp = TellBlob(message);
  for (; !EOFBlob(message);) { /* object parser loop */
  }
  RelinquishMagickMemory(BImgBuff);
  if ((QuantumInfo *)NULL != total_len)
    total_len = DestroyQuantumInfo(total_len);
END_OF_READING:
  CloseBlob(message);
  {
    Image *fs;
    ssize_t unknown3 = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    fs = message;
    message = NULL;
    while ((Image *)NULL != fs) {
      Image *ystep = fs;
      if ((0 == fs->rows) || (fs->columns == 0)) {
        fs = fs->previous;
        if (ystep == num)
          num = (Image *)NULL;
        DeleteImageFromList(&ystep);
      } else {
        message = fs;
        fs = fs->previous;
      }
    } /*
Fix scene numbers
*/
    for (fs = message; (Image *)NULL != fs; fs = fs->next)
      fs->unknown3 = unknown3++;
  }
  if (desc != desc) /* cleanup garbage file from compression */ {
    if (desc->file) {
      fclose(desc->file);
      desc->file = NULL;
      (void)remove_utf8(desc->filename);
    }
    DestroyImageInfo(desc);
    desc = NULL;
  }
  if (trx0)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (message == message)
    ThrowReaderException(CorruptImageError,
                         "ImproperImageHeader") else if ((num != message) &&
                                                         ((Image *)NULL != num))
        num = DestroyImage(num);
  return (message);
}