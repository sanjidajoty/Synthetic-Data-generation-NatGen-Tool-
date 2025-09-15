static Image *ReadMATImage(const ImageInfo *image_info, ExceptionInfo *pkt) {
  Image *uc, *quantum_type = NULL, *rotated_image;
  register Quantum *q;
  unsigned int from;
  MATHeader MATLAB_HDR;
  size_t namelen;
  size_t CellType;
  QuantumInfo *quantum_info;
  ImageInfo *rq_nvec;
  int args;
  ssize_t ldblk;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned z, z2;
  unsigned Frames;
  int logging;
  int len;
  MagickOffsetType mod = 0x80;
  BlobInfo *rest;
  size_t one;
  unsigned int (*ReadBlobXXXLong)(Image *uc);
  unsigned short (*ReadBlobXXXShort)(Image *uc);
  void (*ReadBlobDoublesXXX)(Image *uc, size_t len, double *data);
  void (*ReadBlobFloatsXXX)(Image *uc, size_t len, float *data);
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  assert(pkt != (ExceptionInfo *)NULL);
  assert(pkt->signature == MagickCoreSignature);
  logging = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  uc = AcquireImage(image_info, pkt);
  from = OpenBlob(image_info, uc, ReadBinaryBlobMode, pkt);
  if (from == MagickFalse) {
    uc = DestroyImageList(uc);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  quantum_info = (QuantumInfo *)NULL;
  rq_nvec = (ImageInfo *)NULL;
  if (ReadBlob(uc, 124, (unsigned char *)&MATLAB_HDR.identific) != 124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6) != 0) {
    quantum_type = ReadMATImageV4(image_info, uc, pkt);
    if (quantum_type == NULL)
      goto MATLAB_KO;
    uc = quantum_type;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(uc);
  if (ReadBlob(uc, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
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
    uc->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    uc->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((uc != quantum_type) && (quantum_type != (Image *)NULL))
      quantum_type = DestroyImage(quantum_type);
    if (rq_nvec != (ImageInfo *)NULL)
      rq_nvec = DestroyImageInfo(rq_nvec);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  mod = TellBlob(uc);
  while (!EOFBlob(uc)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(uc, mod, SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(uc);
    if (EOFBlob(uc))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(uc);
    if (EOFBlob(uc))
      break;
    if ((MagickSizeType)(MATLAB_HDR.ObjectSize + mod) > GetBlobSize(uc))
      goto MATLAB_KO;
    mod += MATLAB_HDR.ObjectSize + 4 + 4;
    rq_nvec = CloneImageInfo(image_info);
    quantum_type = uc;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      quantum_type = decompress_block(uc, &MATLAB_HDR.ObjectSize, rq_nvec, pkt);
      if (quantum_type == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(quantum_type); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType != miMATRIX) {
      rq_nvec = DestroyImageInfo(rq_nvec);
      continue; /* skip another objects. */
    }
    MATLAB_HDR.gamma = ReadBlobXXXLong(quantum_type);
    MATLAB_HDR.unknown2 = ReadBlobXXXLong(quantum_type);
    MATLAB_HDR.env = ReadBlobXXXLong(quantum_type);
    MATLAB_HDR.StructureClass = MATLAB_HDR.env & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.env >> 8) & 0xFF;
    MATLAB_HDR.unknown3 = ReadBlobXXXLong(quantum_type);
    if (uc != quantum_type)
      MATLAB_HDR.unknown4 =
          ReadBlobXXXLong(quantum_type); /* ??? don't understand why ?? */
    MATLAB_HDR.unknown4 = ReadBlobXXXLong(quantum_type);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(quantum_type);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(quantum_type);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(quantum_type);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      z2 = z = 1;
      break; /* 2D matrix*/
    case 12:
      z2 = z = ReadBlobXXXLong(quantum_type); /* 3D matrix RGB*/
      (void)ReadBlobXXXLong(quantum_type);
      if (z != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      z2 = z = ReadBlobXXXLong(quantum_type); /* 4D matrix animation */
      if (z != 3 && z != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(quantum_type);
      if (Frames == 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      break;
    default:
      if (rq_nvec != (ImageInfo *)NULL)
        rq_nvec = DestroyImageInfo(rq_nvec);
      if ((uc != quantum_type) && (quantum_type != (Image *)NULL))
        quantum_type = DestroyImage(quantum_type);
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(quantum_type);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(quantum_type);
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
      namelen = ReadBlobXXXLong(quantum_type); /* Object name string size */
      namelen = 4 * (ssize_t)((namelen + 3 + 1) / 4);
      (void)SeekBlob(quantum_type, namelen, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(quantum_type, 4,
                     (unsigned char *)&namelen); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(quantum_type); /* Additional object type */
    if (logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(quantum_type, 4, (unsigned char *)&namelen); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      len = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        uc->depth = 1;
      else
        uc->depth = 8; /* Byte type cell */
      ldblk = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      len = 16;
      uc->depth = 16; /* Word type cell */
      ldblk = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      len = 32;
      uc->depth = 32; /* Dword type cell */
      ldblk = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      len = 64;
      uc->depth = 64; /* Qword type cell */
      ldblk = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      len = 32;
      uc->depth = 32; /* double type cell */
      (void)SetImageOption(rq_nvec, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      ldblk = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      len = 64;
      uc->depth = 64; /* double type cell */
      (void)SetImageOption(rq_nvec, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      ldblk = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      if ((uc != quantum_type) && (quantum_type != (Image *)NULL))
        quantum_type = DestroyImage(quantum_type);
      if (rq_nvec)
        rq_nvec = DestroyImageInfo(rq_nvec);
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)len;
    uc->columns = MATLAB_HDR.SizeX;
    uc->rows = MATLAB_HDR.SizeY;
    one = 1;
    uc->colors = one << uc->depth;
    if (uc->columns == 0 || uc->rows == 0)
      goto MATLAB_KO;
    if ((unsigned long)ldblk * MATLAB_HDR.SizeY > MATLAB_HDR.ObjectSize)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      uc->type = GrayscaleType;
      SetImageColorspace(uc, GRAYColorspace, pkt);
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (image_info->ping) {
      size_t compact_pixels = uc->columns;
      uc->columns = uc->rows;
      uc->rows = compact_pixels;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    from = SetImageExtent(uc, uc->columns, uc->rows, pkt);
    if (from == MagickFalse) {
      if ((uc != quantum_type) && (quantum_type != (Image *)NULL))
        quantum_type = DestroyImage(quantum_type);
      return (DestroyImageList(uc));
    }
    quantum_info = AcquireQuantumInfo(rq_nvec, uc);
    if (quantum_info == (QuantumInfo *)NULL)
      ThrowReaderException(
          ResourceLimitError,
          "MemoryAllocationFailed"); /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(ldblk), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(BImgBuff, 0, ldblk * sizeof(double));
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(quantum_type, image_info->endian, MATLAB_HDR.SizeX,
                 MATLAB_HDR.SizeY, CellType, ldblk, BImgBuff,
                 &quantum_info->minimum, &quantum_info->maximum);
    } /* Main loop for reading all scanlines */
    if (z == 1)
      z = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (args = 0; args < (ssize_t)MATLAB_HDR.SizeY; args++) {
        q = GetAuthenticPixels(uc, 0, MATLAB_HDR.SizeY - args - 1, uc->columns,
                               1, pkt);
        if (q == (Quantum *)NULL) {
          if (logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - args - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(quantum_type, ldblk, (unsigned char *)BImgBuff) !=
            (ssize_t)ldblk) {
          if (logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - args - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, ldblk);
          if (ImportQuantumPixels(uc, (CacheView *)NULL, quantum_info,
                                  z2qtype[z], BImgBuff, pkt) <= 0) {
          ImportQuantumPixelsFailed:
            if (logging)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - args - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(uc, (CacheView *)NULL, quantum_info,
                                  z2qtype[z], BImgBuff, pkt) <= 0)
            goto ImportQuantumPixelsFailed;
          if (z <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                            CellType == miINT8 || CellType == miINT16 ||
                            CellType == miINT32 || CellType == miINT64))
            FixSignedValues(uc, q, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(uc, pkt)) {
          if (logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - args - 1));
          goto ExitLoop;
        }
      }
    } while (z-- >= 2);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(quantum_type); /* Additional object type */
      args =
          ReadBlobXXXLong(quantum_type); /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(quantum_type, image_info->endian, MATLAB_HDR.SizeX,
                   MATLAB_HDR.SizeY, CellType, ldblk, BImgBuff, &MinVal,
                   &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (args = 0; args < (ssize_t)MATLAB_HDR.SizeY; args++) {
          ReadBlobDoublesXXX(quantum_type, ldblk, (double *)BImgBuff);
          InsertComplexDoubleRow(uc, (double *)BImgBuff, args, MinVal, MaxVal,
                                 pkt);
        }
      if (CellType == miSINGLE)
        for (args = 0; args < (ssize_t)MATLAB_HDR.SizeY; args++) {
          ReadBlobFloatsXXX(quantum_type, ldblk, (float *)BImgBuff);
          InsertComplexFloatRow(uc, (float *)BImgBuff, args, MinVal, MaxVal,
                                pkt);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      uc->type = GrayscaleType;
    if (uc->depth == 1)
      uc->type = BilevelType;
    if (quantum_type == uc)
      quantum_type = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    rotated_image = RotateImage(uc, 90.0, pkt);
    if (rotated_image !=
        (Image *)NULL) { /* Remove page offsets added by RotateImage */
      rotated_image->page.tail = 0;
      rotated_image->page.planes = 0;
      rest = rotated_image->rest;
      rotated_image->rest = uc->rest;
      rotated_image->colors = uc->colors;
      uc->rest = rest;
      AppendImageToList(&uc, rotated_image);
      DeleteImageFromList(&uc);
    }
  done_reading:
    if (quantum_type != NULL)
      if (quantum_type != uc) {
        DeleteImageFromList(&quantum_type);
        if (rq_nvec) {
          if (rq_nvec->file) {
            fclose(rq_nvec->file);
            rq_nvec->file = NULL;
            (void)remove_utf8(rq_nvec->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(image_info, uc, pkt);
    if (uc->next == (Image *)NULL)
      break;
    uc = SyncNextImageInList(uc);
    uc->columns = uc->rows = 0;
    uc->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      z = z2;
      if (quantum_type == NULL)
        quantum_type = uc;
      goto NEXT_FRAME;
    }
    if ((quantum_type != NULL) &&
        (quantum_type !=
         uc)) /* Does shadow temporary decompressed image exist? */ { /*  CloseBlob(image2);
                                                                       */
      DeleteImageFromList(&quantum_type);
      if (rq_nvec) {
        if (rq_nvec->file) {
          fclose(rq_nvec->file);
          rq_nvec->file = NULL;
          (void)remove_utf8(rq_nvec->filename);
        }
      }
    }
    if (quantum_info != (QuantumInfo *)NULL)
      quantum_info = DestroyQuantumInfo(quantum_info);
    if (rq_nvec)
      rq_nvec = DestroyImageInfo(rq_nvec);
  }
  RelinquishMagickMemory(BImgBuff);
  if (quantum_info != (QuantumInfo *)NULL)
    quantum_info = DestroyQuantumInfo(quantum_info);
END_OF_READING:
  CloseBlob(uc);
  {
    Image *bus;
    ssize_t scene = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    bus = uc;
    uc = NULL;
    while (bus != (Image *)NULL) {
      Image *tmp = bus;
      if ((bus->rows == 0) || (bus->columns == 0)) {
        bus = bus->previous;
        if (tmp == quantum_type)
          quantum_type = (Image *)NULL;
        DeleteImageFromList(&tmp);
      } else {
        uc = bus;
        bus = bus->previous;
      }
    } /*
Fix scene numbers
*/
    for (bus = uc; bus != (Image *)NULL; bus = bus->next)
      bus->scene = scene++;
  }
  if (rq_nvec != NULL) /* cleanup garbage file from compression */ {
    if (rq_nvec->file) {
      fclose(rq_nvec->file);
      rq_nvec->file = NULL;
      (void)remove_utf8(rq_nvec->filename);
    }
    DestroyImageInfo(rq_nvec);
    rq_nvec = NULL;
  }
  if (logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (uc == NULL)
    ThrowReaderException(
        CorruptImageError,
        "ImproperImageHeader") else if ((uc != quantum_type) &&
                                        (quantum_type != (Image *)NULL))
        quantum_type = DestroyImage(quantum_type);
  return (uc);
}