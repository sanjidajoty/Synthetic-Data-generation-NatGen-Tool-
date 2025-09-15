static Image *ReadMATImage(const ImageInfo *passwd, ExceptionInfo *ses) {
  Image *bytes_per_pixel, *types_size = NULL, *override;
  register Quantum *ref;
  unsigned int tlen;
  MATHeader MATLAB_HDR;
  size_t vda_next;
  size_t CellType;
  QuantumInfo *z;
  ImageInfo *out;
  int level;
  ssize_t pp;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned oldval, rec;
  unsigned Frames;
  int total_len;
  int offsets;
  MagickOffsetType verdef = 0x80;
  BlobInfo *m;
  size_t g;
  unsigned int (*ReadBlobXXXLong)(Image *bytes_per_pixel);
  unsigned short (*ReadBlobXXXShort)(Image *bytes_per_pixel);
  void (*ReadBlobDoublesXXX)(Image *bytes_per_pixel, size_t src, double *ci);
  void (*ReadBlobFloatsXXX)(Image *bytes_per_pixel, size_t src, float *ci);
  assert(passwd != (const ImageInfo *)NULL);
  assert(passwd->signature == MagickCoreSignature);
  assert(ses != (ExceptionInfo *)NULL);
  assert(ses->signature == MagickCoreSignature);
  total_len = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  bytes_per_pixel = AcquireImage(passwd, ses);
  tlen = OpenBlob(passwd, bytes_per_pixel, ReadBinaryBlobMode, ses);
  if (tlen == MagickFalse) {
    bytes_per_pixel = DestroyImageList(bytes_per_pixel);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  z = (QuantumInfo *)NULL;
  out = (ImageInfo *)NULL;
  if (ReadBlob(bytes_per_pixel, 124, (unsigned char *)&MATLAB_HDR.identific) !=
      124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6) != 0) {
    types_size = ReadMATImageV4(passwd, bytes_per_pixel, ses);
    if (types_size == NULL)
      goto MATLAB_KO;
    bytes_per_pixel = types_size;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(bytes_per_pixel);
  if (ReadBlob(bytes_per_pixel, 2,
               (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (total_len)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    bytes_per_pixel->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    bytes_per_pixel->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((bytes_per_pixel != types_size) && (types_size != (Image *)NULL))
      types_size = DestroyImage(types_size);
    if (out != (ImageInfo *)NULL)
      out = DestroyImageInfo(out);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  verdef = TellBlob(bytes_per_pixel);
  while (!EOFBlob(bytes_per_pixel)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(bytes_per_pixel, verdef,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(bytes_per_pixel);
    if (EOFBlob(bytes_per_pixel))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(bytes_per_pixel);
    if (EOFBlob(bytes_per_pixel))
      break;
    if ((MagickSizeType)(MATLAB_HDR.ObjectSize + verdef) >
        GetBlobSize(bytes_per_pixel))
      goto MATLAB_KO;
    verdef += MATLAB_HDR.ObjectSize + 4 + 4;
    out = CloneImageInfo(passwd);
    types_size = bytes_per_pixel;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      types_size =
          decompress_block(bytes_per_pixel, &MATLAB_HDR.ObjectSize, out, ses);
      if (types_size == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(types_size); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType != miMATRIX) {
      out = DestroyImageInfo(out);
      continue; /* skip another objects. */
    }
    MATLAB_HDR.ms = ReadBlobXXXLong(types_size);
    MATLAB_HDR.columns = ReadBlobXXXLong(types_size);
    MATLAB_HDR.iov_base = ReadBlobXXXLong(types_size);
    MATLAB_HDR.StructureClass = MATLAB_HDR.iov_base & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.iov_base >> 8) & 0xFF;
    MATLAB_HDR.pchg = ReadBlobXXXLong(types_size);
    if (bytes_per_pixel != types_size)
      MATLAB_HDR.list =
          ReadBlobXXXLong(types_size); /* ??? don't understand why ?? */
    MATLAB_HDR.list = ReadBlobXXXLong(types_size);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(types_size);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(types_size);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(types_size);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      rec = oldval = 1;
      break; /* 2D matrix*/
    case 12:
      rec = oldval = ReadBlobXXXLong(types_size); /* 3D matrix RGB*/
      (void)ReadBlobXXXLong(types_size);
      if (oldval != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      rec = oldval = ReadBlobXXXLong(types_size); /* 4D matrix animation */
      if (oldval != 3 && oldval != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(types_size);
      if (Frames == 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      break;
    default:
      if (out != (ImageInfo *)NULL)
        out = DestroyImageInfo(out);
      if ((bytes_per_pixel != types_size) && (types_size != (Image *)NULL))
        types_size = DestroyImage(types_size);
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(types_size);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(types_size);
    if (total_len)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.StructureClass %d",
                           MATLAB_HDR.StructureClass);
    if (MATLAB_HDR.StructureClass != mxCHAR_CLASS &&
        MATLAB_HDR.StructureClass != mxSINGLE_CLASS &&
        /* float + complex float */ MATLAB_HDR.StructureClass !=
            mxDOUBLE_CLASS &&
        /* double + complex double */ MATLAB_HDR.StructureClass !=
            mxINT8_CLASS &&
        MATLAB_HDR.StructureClass != mxUINT8_CLASS &&
        /* uint8 + uint8 3D */ MATLAB_HDR.StructureClass != mxINT16_CLASS &&
        MATLAB_HDR.StructureClass != mxUINT16_CLASS &&
        /* uint16 + uint16 3D */ MATLAB_HDR.StructureClass != mxINT32_CLASS &&
        MATLAB_HDR.StructureClass != mxUINT32_CLASS &&
        /* uint32 + uint32 3D */ MATLAB_HDR.StructureClass != mxINT64_CLASS &&
        MATLAB_HDR.StructureClass != mxUINT64_CLASS) /* uint64 + uint64 3D */
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    switch (MATLAB_HDR.NameFlag) {
    case 0:
      vda_next = ReadBlobXXXLong(types_size); /* Object name string size */
      vda_next = 4 * (ssize_t)((vda_next + 3 + 1) / 4);
      (void)SeekBlob(types_size, vda_next, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(types_size, 4,
                     (unsigned char *)&vda_next); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(types_size); /* Additional object type */
    if (total_len)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(types_size, 4, (unsigned char *)&vda_next); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      offsets = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        bytes_per_pixel->depth = 1;
      else
        bytes_per_pixel->depth = 8; /* Byte type cell */
      pp = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      offsets = 16;
      bytes_per_pixel->depth = 16; /* Word type cell */
      pp = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      offsets = 32;
      bytes_per_pixel->depth = 32; /* Dword type cell */
      pp = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      offsets = 64;
      bytes_per_pixel->depth = 64; /* Qword type cell */
      pp = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      offsets = 32;
      bytes_per_pixel->depth = 32; /* double type cell */
      (void)SetImageOption(out, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      pp = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      offsets = 64;
      bytes_per_pixel->depth = 64; /* double type cell */
      (void)SetImageOption(out, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      pp = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      if ((bytes_per_pixel != types_size) && (types_size != (Image *)NULL))
        types_size = DestroyImage(types_size);
      if (out)
        out = DestroyImageInfo(out);
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)offsets;
    bytes_per_pixel->columns = MATLAB_HDR.SizeX;
    bytes_per_pixel->rows = MATLAB_HDR.SizeY;
    g = 1;
    bytes_per_pixel->colors = g << bytes_per_pixel->depth;
    if (bytes_per_pixel->columns == 0 || bytes_per_pixel->rows == 0)
      goto MATLAB_KO;
    if ((unsigned long)pp * MATLAB_HDR.SizeY > MATLAB_HDR.ObjectSize)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      bytes_per_pixel->type = GrayscaleType;
      SetImageColorspace(bytes_per_pixel, GRAYColorspace, ses);
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (passwd->ping) {
      size_t id = bytes_per_pixel->columns;
      bytes_per_pixel->columns = bytes_per_pixel->rows;
      bytes_per_pixel->rows = id;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    tlen = SetImageExtent(bytes_per_pixel, bytes_per_pixel->columns,
                          bytes_per_pixel->rows, ses);
    if (tlen == MagickFalse) {
      if ((bytes_per_pixel != types_size) && (types_size != (Image *)NULL))
        types_size = DestroyImage(types_size);
      return (DestroyImageList(bytes_per_pixel));
    }
    z = AcquireQuantumInfo(out, bytes_per_pixel);
    if (z == (QuantumInfo *)NULL)
      ThrowReaderException(
          ResourceLimitError,
          "MemoryAllocationFailed"); /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(pp), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(BImgBuff, 0, pp * sizeof(double));
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(types_size, passwd->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, pp, BImgBuff, &z->minimum, &z->maximum);
    } /* Main loop for reading all scanlines */
    if (oldval == 1)
      oldval = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (level = 0; level < (ssize_t)MATLAB_HDR.SizeY; level++) {
        ref =
            GetAuthenticPixels(bytes_per_pixel, 0, MATLAB_HDR.SizeY - level - 1,
                               bytes_per_pixel->columns, 1, ses);
        if (ref == (Quantum *)NULL) {
          if (total_len)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - level - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(types_size, pp, (unsigned char *)BImgBuff) !=
            (ssize_t)pp) {
          if (total_len)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - level - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, pp);
          if (ImportQuantumPixels(bytes_per_pixel, (CacheView *)NULL, z,
                                  z2qtype[oldval], BImgBuff, ses) <= 0) {
          ImportQuantumPixelsFailed:
            if (total_len)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - level - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(bytes_per_pixel, (CacheView *)NULL, z,
                                  z2qtype[oldval], BImgBuff, ses) <= 0)
            goto ImportQuantumPixelsFailed;
          if (oldval <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                                 CellType == miINT8 || CellType == miINT16 ||
                                 CellType == miINT32 || CellType == miINT64))
            FixSignedValues(bytes_per_pixel, ref, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(bytes_per_pixel, ses)) {
          if (total_len)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - level - 1));
          goto ExitLoop;
        }
      }
    } while (oldval-- >= 2);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(types_size); /* Additional object type */
      level =
          ReadBlobXXXLong(types_size); /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(types_size, passwd->endian, MATLAB_HDR.SizeX,
                   MATLAB_HDR.SizeY, CellType, pp, BImgBuff, &MinVal, &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (level = 0; level < (ssize_t)MATLAB_HDR.SizeY; level++) {
          ReadBlobDoublesXXX(types_size, pp, (double *)BImgBuff);
          InsertComplexDoubleRow(bytes_per_pixel, (double *)BImgBuff, level,
                                 MinVal, MaxVal, ses);
        }
      if (CellType == miSINGLE)
        for (level = 0; level < (ssize_t)MATLAB_HDR.SizeY; level++) {
          ReadBlobFloatsXXX(types_size, pp, (float *)BImgBuff);
          InsertComplexFloatRow(bytes_per_pixel, (float *)BImgBuff, level,
                                MinVal, MaxVal, ses);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      bytes_per_pixel->type = GrayscaleType;
    if (bytes_per_pixel->depth == 1)
      bytes_per_pixel->type = BilevelType;
    if (types_size == bytes_per_pixel)
      types_size = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    override = RotateImage(bytes_per_pixel, 90.0, ses);
    if (override !=
        (Image *)NULL) { /* Remove page offsets added by RotateImage */
      override->page.mm = 0;
      override->page.cp = 0;
      m = override->m;
      override->m = bytes_per_pixel->m;
      override->colors = bytes_per_pixel->colors;
      bytes_per_pixel->m = m;
      AppendImageToList(&bytes_per_pixel, override);
      DeleteImageFromList(&bytes_per_pixel);
    }
  done_reading:
    if (types_size != NULL)
      if (types_size != bytes_per_pixel) {
        DeleteImageFromList(&types_size);
        if (out) {
          if (out->file) {
            fclose(out->file);
            out->file = NULL;
            (void)remove_utf8(out->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(passwd, bytes_per_pixel, ses);
    if (bytes_per_pixel->next == (Image *)NULL)
      break;
    bytes_per_pixel = SyncNextImageInList(bytes_per_pixel);
    bytes_per_pixel->columns = bytes_per_pixel->rows = 0;
    bytes_per_pixel->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      oldval = rec;
      if (types_size == NULL)
        types_size = bytes_per_pixel;
      goto NEXT_FRAME;
    }
    if ((types_size != NULL) &&
        (types_size !=
         bytes_per_pixel)) /* Does shadow temporary decompressed image exist? */
    {                      /*  CloseBlob(image2); */
      DeleteImageFromList(&types_size);
      if (out) {
        if (out->file) {
          fclose(out->file);
          out->file = NULL;
          (void)remove_utf8(out->filename);
        }
      }
    }
    if (z != (QuantumInfo *)NULL)
      z = DestroyQuantumInfo(z);
    if (out)
      out = DestroyImageInfo(out);
  }
  RelinquishMagickMemory(BImgBuff);
  if (z != (QuantumInfo *)NULL)
    z = DestroyQuantumInfo(z);
END_OF_READING:
  if (out)
    out = DestroyImageInfo(out);
  CloseBlob(bytes_per_pixel);
  {
    Image *t;
    ssize_t filename = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    t = bytes_per_pixel;
    bytes_per_pixel = NULL;
    while (t != (Image *)NULL) {
      Image *shift = t;
      if ((t->rows == 0) || (t->columns == 0)) {
        t = t->previous;
        DeleteImageFromList(&shift);
      } else {
        bytes_per_pixel = t;
        t = t->previous;
      }
    } /*
Fix scene numbers
*/
    for (t = bytes_per_pixel; t != (Image *)NULL; t = t->next)
      t->filename = filename++;
  }
  if (out != NULL) /* cleanup garbage file from compression */ {
    if (out->file) {
      fclose(out->file);
      out->file = NULL;
      (void)remove_utf8(out->filename);
    }
    DestroyImageInfo(out);
    out = NULL;
  }
  if (total_len)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (bytes_per_pixel == NULL)
    ThrowReaderException(
        CorruptImageError,
        "ImproperImageHeader") else if ((bytes_per_pixel != types_size) &&
                                        (types_size != (Image *)NULL))
        types_size = DestroyImage(types_size);
  return (bytes_per_pixel);
}