static Image *ReadMATImage(const ImageInfo *bytes, ExceptionInfo *ch) {
  Image *image, *sgnd = NULL, *rotated_image;
  register Quantum *q;
  unsigned int status;
  MATHeader MATLAB_HDR;
  size_t sequence;
  size_t CellType;
  QuantumInfo *quantum_info;
  ImageInfo *tmp2;
  int q;
  ssize_t override;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned quantum, z2;
  unsigned Frames;
  int logging;
  int sample_size;
  MagickOffsetType rt = 0x80;
  BlobInfo *blob;
  size_t one;
  unsigned int (*ReadBlobXXXLong)(Image *image);
  unsigned short (*ReadBlobXXXShort)(Image *image);
  void (*ReadBlobDoublesXXX)(Image *image, size_t rpx, double *data);
  void (*ReadBlobFloatsXXX)(Image *image, size_t rpx, float *data);
  assert(bytes != (const ImageInfo *)NULL);
  assert(bytes->signature == MagickCoreSignature);
  assert(ch != (ExceptionInfo *)NULL);
  assert(ch->signature == MagickCoreSignature);
  logging = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  image = AcquireImage(bytes, ch);
  status = OpenBlob(bytes, image, ReadBinaryBlobMode, ch);
  if (status == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  quantum_info = (QuantumInfo *)NULL;
  tmp2 = (ImageInfo *)NULL;
  if (ReadBlob(image, 124, (unsigned char *)&MATLAB_HDR.identific) != 124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6) != 0) {
    sgnd = ReadMATImageV4(bytes, image, ch);
    if (sgnd == NULL)
      goto MATLAB_KO;
    image = sgnd;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(image);
  if (ReadBlob(image, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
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
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((image != sgnd) && (sgnd != (Image *)NULL))
      sgnd = DestroyImage(sgnd);
    if (tmp2 != (ImageInfo *)NULL)
      tmp2 = DestroyImageInfo(tmp2);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  rt = TellBlob(image);
  while (!EOFBlob(image)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(image, rt,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(image);
    if (EOFBlob(image))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(image);
    if (EOFBlob(image))
      break;
    if ((MagickSizeType)(MATLAB_HDR.ObjectSize + rt) > GetBlobSize(image))
      goto MATLAB_KO;
    rt += MATLAB_HDR.ObjectSize + 4 + 4;
    tmp2 = CloneImageInfo(bytes);
    sgnd = image;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      sgnd = decompress_block(image, &MATLAB_HDR.ObjectSize, tmp2, ch);
      if (sgnd == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(sgnd); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType != miMATRIX) {
      tmp2 = DestroyImageInfo(tmp2);
      continue; /* skip another objects. */
    }
    MATLAB_HDR.unknown1 = ReadBlobXXXLong(sgnd);
    MATLAB_HDR.err = ReadBlobXXXLong(sgnd);
    MATLAB_HDR.blue_primary = ReadBlobXXXLong(sgnd);
    MATLAB_HDR.StructureClass = MATLAB_HDR.blue_primary & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.blue_primary >> 8) & 0xFF;
    MATLAB_HDR.unknown3 = ReadBlobXXXLong(sgnd);
    if (image != sgnd)
      MATLAB_HDR.klinux_errno =
          ReadBlobXXXLong(sgnd); /* ??? don't understand why ?? */
    MATLAB_HDR.klinux_errno = ReadBlobXXXLong(sgnd);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(sgnd);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(sgnd);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(sgnd);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      z2 = quantum = 1;
      break; /* 2D matrix*/
    case 12:
      z2 = quantum = ReadBlobXXXLong(sgnd); /* 3D matrix RGB*/
      (void)ReadBlobXXXLong(sgnd);
      if (quantum != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      z2 = quantum = ReadBlobXXXLong(sgnd); /* 4D matrix animation */
      if (quantum != 3 && quantum != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(sgnd);
      if (Frames == 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      break;
    default:
      if (tmp2 != (ImageInfo *)NULL)
        tmp2 = DestroyImageInfo(tmp2);
      if ((image != sgnd) && (sgnd != (Image *)NULL))
        sgnd = DestroyImage(sgnd);
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(sgnd);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(sgnd);
    if (logging)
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
      sequence = ReadBlobXXXLong(sgnd); /* Object name string size */
      sequence = 4 * (ssize_t)((sequence + 3 + 1) / 4);
      (void)SeekBlob(sgnd, sequence, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(sgnd, 4,
                     (unsigned char *)&sequence); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(sgnd); /* Additional object type */
    if (logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(sgnd, 4, (unsigned char *)&sequence); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      sample_size = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        image->depth = 1;
      else
        image->depth = 8; /* Byte type cell */
      override = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      sample_size = 16;
      image->depth = 16; /* Word type cell */
      override = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      sample_size = 32;
      image->depth = 32; /* Dword type cell */
      override = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      sample_size = 64;
      image->depth = 64; /* Qword type cell */
      override = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      sample_size = 32;
      image->depth = 32; /* double type cell */
      (void)SetImageOption(tmp2, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      override = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      sample_size = 64;
      image->depth = 64; /* double type cell */
      (void)SetImageOption(tmp2, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      override = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      if ((image != sgnd) && (sgnd != (Image *)NULL))
        sgnd = DestroyImage(sgnd);
      if (tmp2)
        tmp2 = DestroyImageInfo(tmp2);
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)sample_size;
    image->columns = MATLAB_HDR.SizeX;
    image->rows = MATLAB_HDR.SizeY;
    one = 1;
    image->colors = one << image->depth;
    if (image->columns == 0 || image->rows == 0)
      goto MATLAB_KO;
    if ((unsigned long) override * MATLAB_HDR.SizeY > MATLAB_HDR.ObjectSize)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      image->type = GrayscaleType;
      SetImageColorspace(image, GRAYColorspace, ch);
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (bytes->ping) {
      size_t temp = image->columns;
      image->columns = image->rows;
      image->rows = temp;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    status = SetImageExtent(image, image->columns, image->rows, ch);
    if (status == MagickFalse) {
      if ((image != sgnd) && (sgnd != (Image *)NULL))
        sgnd = DestroyImage(sgnd);
      return (DestroyImageList(image));
    }
    quantum_info = AcquireQuantumInfo(tmp2, image);
    if (quantum_info == (QuantumInfo *)NULL)
      ThrowReaderException(
          ResourceLimitError,
          "MemoryAllocationFailed"); /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(override),
        sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(BImgBuff, 0, override * sizeof(double));
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(sgnd, bytes->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, override, BImgBuff, &quantum_info->minimum,
                 &quantum_info->maximum);
    } /* Main loop for reading all scanlines */
    if (quantum == 1)
      quantum = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (q = 0; q < (ssize_t)MATLAB_HDR.SizeY; q++) {
        q = GetAuthenticPixels(image, 0, MATLAB_HDR.SizeY - q - 1,
                               image->columns, 1, ch);
        if (q == (Quantum *)NULL) {
          if (logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - q - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(sgnd, override, (unsigned char *)BImgBuff) !=
            (ssize_t) override) {
          if (logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - q - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, override);
          if (ImportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                  z2qtype[quantum], BImgBuff, ch) <= 0) {
          ImportQuantumPixelsFailed:
            if (logging)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - q - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                  z2qtype[quantum], BImgBuff, ch) <= 0)
            goto ImportQuantumPixelsFailed;
          if (quantum <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                                  CellType == miINT8 || CellType == miINT16 ||
                                  CellType == miINT32 || CellType == miINT64))
            FixSignedValues(image, q, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(image, ch)) {
          if (logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - q - 1));
          goto ExitLoop;
        }
      }
    } while (quantum-- >= 2);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(sgnd); /* Additional object type */
      q = ReadBlobXXXLong(sgnd);        /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(sgnd, bytes->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                   CellType, override, BImgBuff, &MinVal, &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (q = 0; q < (ssize_t)MATLAB_HDR.SizeY; q++) {
          ReadBlobDoublesXXX(sgnd, override, (double *)BImgBuff);
          InsertComplexDoubleRow(image, (double *)BImgBuff, q, MinVal, MaxVal,
                                 ch);
        }
      if (CellType == miSINGLE)
        for (q = 0; q < (ssize_t)MATLAB_HDR.SizeY; q++) {
          ReadBlobFloatsXXX(sgnd, override, (float *)BImgBuff);
          InsertComplexFloatRow(image, (float *)BImgBuff, q, MinVal, MaxVal,
                                ch);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      image->type = GrayscaleType;
    if (image->depth == 1)
      image->type = BilevelType;
    if (sgnd == image)
      sgnd = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    rotated_image = RotateImage(image, 90.0, ch);
    if (rotated_image !=
        (Image *)NULL) { /* Remove page offsets added by RotateImage */
      rotated_image->page.mask = 0;
      rotated_image->page.input = 0;
      blob = rotated_image->blob;
      rotated_image->blob = image->blob;
      rotated_image->colors = image->colors;
      image->blob = blob;
      AppendImageToList(&image, rotated_image);
      DeleteImageFromList(&image);
    }
  done_reading:
    if (sgnd != NULL)
      if (sgnd != image) {
        DeleteImageFromList(&sgnd);
        if (tmp2) {
          if (tmp2->file) {
            fclose(tmp2->file);
            tmp2->file = NULL;
            (void)remove_utf8(tmp2->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(bytes, image, ch);
    if (image->next == (Image *)NULL)
      break;
    image = SyncNextImageInList(image);
    image->columns = image->rows = 0;
    image->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      quantum = z2;
      if (sgnd == NULL)
        sgnd = image;
      goto NEXT_FRAME;
    }
    if ((sgnd != NULL) &&
        (sgnd !=
         image)) /* Does shadow temporary decompressed image exist? */ { /*  CloseBlob(image2);
                                                                          */
      DeleteImageFromList(&sgnd);
      if (tmp2) {
        if (tmp2->file) {
          fclose(tmp2->file);
          tmp2->file = NULL;
          (void)remove_utf8(tmp2->filename);
        }
      }
    }
    if (quantum_info != (QuantumInfo *)NULL)
      quantum_info = DestroyQuantumInfo(quantum_info);
    if (tmp2)
      tmp2 = DestroyImageInfo(tmp2);
  }
  RelinquishMagickMemory(BImgBuff);
  if (quantum_info != (QuantumInfo *)NULL)
    quantum_info = DestroyQuantumInfo(quantum_info);
END_OF_READING:
  if (tmp2)
    tmp2 = DestroyImageInfo(tmp2);
  CloseBlob(image);
  {
    Image *p;
    ssize_t x = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    p = image;
    image = NULL;
    while (p != (Image *)NULL) {
      Image *tmp = p;
      if ((p->rows == 0) || (p->columns == 0)) {
        p = p->previous;
        DeleteImageFromList(&tmp);
      } else {
        image = p;
        p = p->previous;
      }
    } /*
Fix scene numbers
*/
    for (p = image; p != (Image *)NULL; p = p->next)
      p->x = x++;
  }
  if (tmp2 != NULL) /* cleanup garbage file from compression */ {
    if (tmp2->file) {
      fclose(tmp2->file);
      tmp2->file = NULL;
      (void)remove_utf8(tmp2->filename);
    }
    DestroyImageInfo(tmp2);
    tmp2 = NULL;
  }
  if (logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (image == NULL)
    ThrowReaderException(
        CorruptImageError,
        "ImproperImageHeader") else if ((image != sgnd) &&
                                        (sgnd != (Image *)NULL)) sgnd =
        DestroyImage(sgnd);
  return (image);
}