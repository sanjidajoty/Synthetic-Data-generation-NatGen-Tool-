static Image *ReadMATImage(const ImageInfo *planes, ExceptionInfo *message) {
  Image *image, *sbuf = NULL, *prclyrno;
  PixelPacket *pixel;
  unsigned int bpp;
  MATHeader MATLAB_HDR;
  size_t type;
  size_t CellType;
  QuantumInfo *quantum_info;
  ImageInfo *clone_info;
  int ref;
  ssize_t ldblk;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned anal, z2;
  unsigned Frames;
  int format;
  int sample_size;
  MagickOffsetType x1 = 0x80;
  BlobInfo *blob;
  size_t one;
  unsigned int (*ReadBlobXXXLong)(Image *image);
  unsigned short (*ReadBlobXXXShort)(Image *image);
  void (*ReadBlobDoublesXXX)(Image *image, size_t bits, double *source);
  void (*ReadBlobFloatsXXX)(Image *image, size_t bits, float *source);
  assert(planes != (const ImageInfo *)NULL);
  assert(planes->signature == MagickSignature);
  assert(message != (ExceptionInfo *)NULL);
  assert(message->signature == MagickSignature);
  format = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  image = AcquireImage(planes);
  bpp = OpenBlob(planes, image, ReadBinaryBlobMode, message);
  if (bpp == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  clone_info = CloneImageInfo(planes);
  if (ReadBlob(image, 124, (unsigned char *)&MATLAB_HDR.identific) != 124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(image);
  if (ReadBlob(image, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (format)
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
  x1 = TellBlob(image);
  while (!EOFBlob(image)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(image, x1,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(image);
    if (EOFBlob(image))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(image);
    if (EOFBlob(image))
      break;
    x1 += MATLAB_HDR.ObjectSize + 4 + 4;
    sbuf = image;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      sbuf = DecompressBlock(image, MATLAB_HDR.ObjectSize, clone_info, message);
      if (sbuf == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(sbuf); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType !=
               miMATRIX) continue; /* skip another objects. */
    MATLAB_HDR.compression = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.unknown2 = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.unknown5 = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.StructureClass = MATLAB_HDR.unknown5 & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.unknown5 >> 8) & 0xFF;
    MATLAB_HDR.unknown3 = ReadBlobXXXLong(sbuf);
    if (image != sbuf)
      MATLAB_HDR.regs = ReadBlobXXXLong(sbuf); /* ??? don't understand why ?? */
    MATLAB_HDR.regs = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(sbuf);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      z2 = anal = 1;
      break; /* 2D matrix*/
    case 12:
      z2 = anal = ReadBlobXXXLong(sbuf); /* 3D matrix RGB*/
      Unknown6 = ReadBlobXXXLong(sbuf);
      (void)Unknown6;
      if (anal != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      z2 = anal = ReadBlobXXXLong(sbuf); /* 4D matrix animation */
      if (anal != 3 && anal != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(sbuf);
      break;
    default:
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(sbuf);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(sbuf);
    if (format)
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
      type = ReadBlobXXXLong(sbuf); /* Object name string size */
      type = 4 * (ssize_t)((type + 3 + 1) / 4);
      (void)SeekBlob(sbuf, type, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(sbuf, 4, (unsigned char *)&type); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(sbuf); /* Additional object type */
    if (format)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(sbuf, 4, (unsigned char *)&type); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      sample_size = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        image->depth = 1;
      else
        image->depth = 8; /* Byte type cell */
      ldblk = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      sample_size = 16;
      image->depth = 16; /* Word type cell */
      ldblk = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      sample_size = 32;
      image->depth = 32; /* Dword type cell */
      ldblk = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      sample_size = 64;
      image->depth = 64; /* Qword type cell */
      ldblk = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      sample_size = 32;
      image->depth = 32; /* double type cell */
      (void)SetImageOption(clone_info, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      ldblk = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      sample_size = 64;
      image->depth = 64; /* double type cell */
      (void)SetImageOption(clone_info, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      ldblk = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)sample_size;
    image->columns = MATLAB_HDR.SizeX;
    image->rows = MATLAB_HDR.SizeY;
    quantum_info = AcquireQuantumInfo(clone_info, image);
    if (quantum_info == (QuantumInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    one = 1;
    image->colors = one << image->depth;
    if (image->columns == 0 || image->rows == 0)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      SetImageColorspace(image, GRAYColorspace);
      image->type = GrayscaleType;
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (planes->ping) {
      size_t temp = image->columns;
      image->columns = image->rows;
      image->rows = temp;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    bpp = SetImageExtent(image, image->columns, image->rows);
    if (bpp == MagickFalse) {
      InheritException(message, &image->message);
      return (DestroyImageList(image));
    } /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(ldblk), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(sbuf, planes->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, ldblk, BImgBuff, &quantum_info->minimum,
                 &quantum_info->maximum);
    } /* Main loop for reading all scanlines */
    if (anal == 1)
      anal = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (ref = 0; ref < (ssize_t)MATLAB_HDR.SizeY; ref++) {
        pixel = GetAuthenticPixels(image, 0, MATLAB_HDR.SizeY - ref - 1,
                                   image->columns, 1, message);
        if (pixel == (PixelPacket *)NULL) {
          if (format)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - ref - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(sbuf, ldblk, (unsigned char *)BImgBuff) !=
            (ssize_t)ldblk) {
          if (format)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - ref - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, ldblk);
          if (ImportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                  z2qtype[anal], BImgBuff, message) <= 0) {
          ImportQuantumPixelsFailed:
            if (format)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - ref - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                  z2qtype[anal], BImgBuff, message) <= 0)
            goto ImportQuantumPixelsFailed;
          if (anal <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                               CellType == miINT8 || CellType == miINT16 ||
                               CellType == miINT32 || CellType == miINT64))
            FixSignedValues(pixel, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(image, message)) {
          if (format)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - ref - 1));
          goto ExitLoop;
        }
      }
    } while (anal-- >= 2);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(sbuf); /* Additional object type */
      ref = ReadBlobXXXLong(sbuf);      /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(sbuf, planes->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                   CellType, ldblk, BImgBuff, &MinVal, &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (ref = 0; ref < (ssize_t)MATLAB_HDR.SizeY; ref++) {
          ReadBlobDoublesXXX(sbuf, ldblk, (double *)BImgBuff);
          InsertComplexDoubleRow((double *)BImgBuff, ref, image, MinVal,
                                 MaxVal);
        }
      if (CellType == miSINGLE)
        for (ref = 0; ref < (ssize_t)MATLAB_HDR.SizeY; ref++) {
          ReadBlobFloatsXXX(sbuf, ldblk, (float *)BImgBuff);
          InsertComplexFloatRow((float *)BImgBuff, ref, image, MinVal, MaxVal);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      image->type = GrayscaleType;
    if (image->depth == 1)
      image->type = BilevelType;
    if (sbuf == image)
      sbuf = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    prclyrno = RotateImage(image, 90.0, message);
    if (prclyrno !=
        (Image *)NULL) { /* Remove page offsets added by RotateImage */
      prclyrno->page.request = 0;
      prclyrno->page.y = 0;
      blob = prclyrno->blob;
      prclyrno->blob = image->blob;
      prclyrno->colors = image->colors;
      image->blob = blob;
      AppendImageToList(&image, prclyrno);
      DeleteImageFromList(&image);
    }
  done_reading:
    if (sbuf != NULL)
      if (sbuf != image) {
        DeleteImageFromList(&sbuf);
        if (clone_info) {
          if (clone_info->file) {
            fclose(clone_info->file);
            clone_info->file = NULL;
            (void)remove_utf8(clone_info->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(planes, image);
    if (image->next == (Image *)NULL)
      break;
    image = SyncNextImageInList(image);
    image->columns = image->rows = 0;
    image->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      anal = z2;
      if (sbuf == NULL)
        sbuf = image;
      goto NEXT_FRAME;
    }
    if (sbuf != NULL)
      if (sbuf !=
          image) /* Does shadow temporary decompressed image exist? */ { /*  CloseBlob(image2);
                                                                          */
        DeleteImageFromList(&sbuf);
        if (clone_info) {
          if (clone_info->file) {
            fclose(clone_info->file);
            clone_info->file = NULL;
            (void)unlink(clone_info->filename);
          }
        }
      }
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
      p->scene = scene++;
  }
  if (clone_info != NULL) /* cleanup garbage file from compression */ {
    if (clone_info->file) {
      fclose(clone_info->file);
      clone_info->file = NULL;
      (void)remove_utf8(clone_info->filename);
    }
    DestroyImageInfo(clone_info);
    clone_info = NULL;
  }
  if (format)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (image == NULL)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (image);
}