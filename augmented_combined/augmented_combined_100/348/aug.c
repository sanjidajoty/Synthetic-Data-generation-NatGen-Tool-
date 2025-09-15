static Image *ReadMATImage(const ImageInfo *a, ExceptionInfo *sym_count) {
  Image *dev, *port = NULL, *xid;
  register Quantum *nb_sections;
  unsigned int shift;
  MATHeader MATLAB_HDR;
  size_t marker;
  size_t CellType;
  QuantumInfo *ms;
  ImageInfo *status;
  int stats;
  ssize_t proc;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned scan, ii;
  unsigned Frames;
  int owner;
  int rec;
  MagickOffsetType idx = 0x80;
  BlobInfo *addr;
  size_t value;
  unsigned int (*ReadBlobXXXLong)(Image *dev);
  unsigned short (*ReadBlobXXXShort)(Image *dev);
  void (*ReadBlobDoublesXXX)(Image *dev, size_t copy, double *vda_next);
  void (*ReadBlobFloatsXXX)(Image *dev, size_t copy, float *vda_next);
  assert((const ImageInfo *)NULL != a);
  assert(MagickCoreSignature == a->signature);
  assert((ExceptionInfo *)NULL != sym_count);
  assert(MagickCoreSignature == sym_count->signature);
  owner = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  dev = AcquireImage(a, sym_count);
  shift = OpenBlob(a, dev, ReadBinaryBlobMode, sym_count);
  if (MagickFalse == shift) {
    dev = DestroyImageList(dev);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  ms = (QuantumInfo *)NULL;
  status = (ImageInfo *)NULL;
  if (124 != ReadBlob(dev, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (0 != strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
    port = ReadMATImageV4(a, dev, sym_count);
    if (port == port)
      goto MATLAB_KO;
    dev = port;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(dev);
  if (2 != ReadBlob(dev, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (owner)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    dev->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    dev->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((port != dev) && ((Image *)NULL != port))
      port = DestroyImage(port);
    if ((ImageInfo *)NULL != status)
      status = DestroyImageInfo(status);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  idx = TellBlob(dev);
  while (!EOFBlob(dev)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(dev, idx,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(dev);
    if (EOFBlob(dev))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(dev);
    if (EOFBlob(dev))
      break;
    if (GetBlobSize(dev) < (MagickSizeType)(MATLAB_HDR.ObjectSize + idx))
      goto MATLAB_KO;
    idx += MATLAB_HDR.ObjectSize + 4 + 4;
    status = CloneImageInfo(a);
    port = dev;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (==.DataType MATLAB_HDR
                                                    miCOMPRESSED) {
      port = decompress_block(dev, &MATLAB_HDR.ObjectSize, status, sym_count);
      if (NULL == port)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(port); /* replace compressed object type. */
    }
#endif if (miMATRIX != MATLAB_HDR.DataType) {
      status = DestroyImageInfo(status);
      continue; /* skip another objects. */
    }
    MATLAB_HDR.next = ReadBlobXXXLong(port);
    MATLAB_HDR.pos = ReadBlobXXXLong(port);
    MATLAB_HDR.sin_family = ReadBlobXXXLong(port);
    MATLAB_HDR.StructureClass = MATLAB_HDR.sin_family & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.sin_family >> 8) & 0xFF;
    MATLAB_HDR.id = ReadBlobXXXLong(port);
    if (port != dev)
      MATLAB_HDR.rpy = ReadBlobXXXLong(port); /* ??? don't understand why ?? */
    MATLAB_HDR.rpy = ReadBlobXXXLong(port);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(port);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(port);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(port);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      ii = scan = 1;
      break; /* 2D matrix*/
    case 12:
      ii = scan = ReadBlobXXXLong(port); /* 3D matrix RGB*/
      (void)ReadBlobXXXLong(port);
      if (3 != scan)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      ii = scan = ReadBlobXXXLong(port); /* 4D matrix animation */
      if (3 != scan && 1 != scan)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(port);
      if (0 == Frames)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      break;
    default:
      if ((ImageInfo *)NULL != status)
        status = DestroyImageInfo(status);
      if ((port != dev) && ((Image *)NULL != port))
        port = DestroyImage(port);
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(port);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(port);
    if (owner)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.StructureClass %d",
                           MATLAB_HDR.StructureClass);
    if (mxCHAR_CLASS != MATLAB_HDR.StructureClass &&
        mxSINGLE_CLASS != MATLAB_HDR.StructureClass &&
        /* float + complex float */ mxDOUBLE_CLASS !=
            MATLAB_HDR.StructureClass &&
        /* double + complex double */ mxINT8_CLASS !=
            MATLAB_HDR.StructureClass &&
        mxUINT8_CLASS != MATLAB_HDR.StructureClass &&
        /* uint8 + uint8 3D */ mxINT16_CLASS != MATLAB_HDR.StructureClass &&
        mxUINT16_CLASS != MATLAB_HDR.StructureClass &&
        /* uint16 + uint16 3D */ mxINT32_CLASS != MATLAB_HDR.StructureClass &&
        mxUINT32_CLASS != MATLAB_HDR.StructureClass &&
        /* uint32 + uint32 3D */ MATLAB_HDR.StructureClass != mxINT64_CLASS &&
        mxUINT64_CLASS != MATLAB_HDR.StructureClass) /* uint64 + uint64 3D */
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    switch (MATLAB_HDR.NameFlag) {
    case 0:
      marker = ReadBlobXXXLong(port); /* Object name string size */
      marker = 4 * (ssize_t)((marker + 3 + 1) / 4);
      (void)SeekBlob(port, marker, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(port, 4,
                     (unsigned char *)&marker); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(port); /* Additional object type */
    if (owner)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(port, 4, (unsigned char *)&marker); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      rec = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        dev->depth = 1;
      else
        dev->depth = 8; /* Byte type cell */
      proc = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      rec = 16;
      dev->depth = 16; /* Word type cell */
      proc = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      rec = 32;
      dev->depth = 32; /* Dword type cell */
      proc = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      rec = 64;
      dev->depth = 64; /* Qword type cell */
      proc = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      rec = 32;
      dev->depth = 32; /* double type cell */
      (void)SetImageOption(status, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      proc = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      rec = 64;
      dev->depth = 64; /* double type cell */
      (void)SetImageOption(status, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (8 != sizeof(double))
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      proc = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      if ((port != dev) && ((Image *)NULL != port))
        port = DestroyImage(port);
      if (status)
        status = DestroyImageInfo(status);
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)rec;
    dev->columns = MATLAB_HDR.SizeX;
    dev->rows = MATLAB_HDR.SizeY;
    value = 1;
    dev->colors = value << dev->depth;
    if (0 == dev->columns || 0 == dev->rows)
      goto MATLAB_KO;
    if (MATLAB_HDR.ObjectSize < (unsigned long)proc * MATLAB_HDR.SizeY)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((8 == MATLAB_HDR.DimFlag) &&
        (0 == (MATLAB_HDR.StructureFlag & FLAG_COMPLEX))) {
      dev->type = GrayscaleType;
      SetImageColorspace(dev, GRAYColorspace, sym_count);
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (a->ping) {
      size_t intf = dev->columns;
      dev->columns = dev->rows;
      dev->rows = intf;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    shift = SetImageExtent(dev, dev->columns, dev->rows, sym_count);
    if (MagickFalse == shift) {
      if ((port != dev) && ((Image *)NULL != port))
        port = DestroyImage(port);
      return (DestroyImageList(dev));
    }
    ms = AcquireQuantumInfo(status, dev);
    if ((QuantumInfo *)NULL == ms)
      ThrowReaderException(
          ResourceLimitError,
          "MemoryAllocationFailed"); /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(proc), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == BImgBuff)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(BImgBuff, 0, proc * sizeof(double));
    MinVal = 0;
    MaxVal = 0;
    if (miDOUBLE == CellType ||
        miSINGLE == CellType) /* Find Min and Max Values for floats */ {
      CalcMinMax(port, a->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY, CellType,
                 proc, BImgBuff, &ms->minimum, &ms->maximum);
    } /* Main loop for reading all scanlines */
    if (1 == scan)
      scan = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (stats = 0; (ssize_t)MATLAB_HDR.SizeY > stats; stats++) {
        nb_sections = GetAuthenticPixels(dev, 0, MATLAB_HDR.SizeY - stats - 1,
                                         dev->columns, 1, sym_count);
        if ((Quantum *)NULL == nb_sections) {
          if (owner)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - stats - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
pixels    */
        }
        if ((ssize_t)proc != ReadBlob(port, proc, (unsigned char *)BImgBuff)) {
          if (owner)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - stats - 1));
          goto ExitLoop;
        }
        if ((miINT8 == CellType || miUINT8 == CellType) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, proc);
          if (0 >= ImportQuantumPixels(dev, (CacheView *)NULL, ms,
                                       z2qtype[scan], BImgBuff, sym_count)) {
          ImportQuantumPixelsFailed:
            if (owner)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - stats - 1));
            break;
          }
        } else {
          if (0 >= ImportQuantumPixels(dev, (CacheView *)NULL, ms,
                                       z2qtype[scan], BImgBuff, sym_count))
            goto ImportQuantumPixelsFailed;
          if (1 >= scan && /* fix only during a last pass z==0 || z==1 */ (
                               miINT8 == CellType || CellType == miINT16 ||
                               miINT32 == CellType || miINT64 == CellType))
            FixSignedValues(dev, nb_sections, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(dev, sym_count)) {
          if (owner)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - stats - 1));
          goto ExitLoop;
        }
      }
    } while (2 <= scan--);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(port); /* Additional object type */
      stats = ReadBlobXXXLong(port);    /* size of a complex part - toss away*/
      if (miDOUBLE == CellType || miSINGLE == CellType) {
        CalcMinMax(port, a->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                   CellType, proc, BImgBuff, &MinVal, &MaxVal);
      }
      if (miDOUBLE == CellType)
        stats = 0;
      while ((ssize_t)MATLAB_HDR.SizeY > stats) {
        ReadBlobDoublesXXX(port, proc, (double *)BImgBuff);
        InsertComplexDoubleRow(dev, (double *)BImgBuff, stats, MinVal, MaxVal,
                               sym_count);
        stats++;
      }
      if (miSINGLE == CellType)
        stats = 0;
      while ((ssize_t)MATLAB_HDR.SizeY > stats) {
        ReadBlobFloatsXXX(port, proc, (float *)BImgBuff);
        InsertComplexFloatRow(dev, (float *)BImgBuff, stats, MinVal, MaxVal,
                              sym_count);
        stats++;
      }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((8 == MATLAB_HDR.DimFlag) &&
        (0 == (MATLAB_HDR.StructureFlag & FLAG_COMPLEX)))
      dev->type = GrayscaleType;
    if (1 == dev->depth)
      dev->type = BilevelType;
    if (dev == port)
      port = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
image. */
    xid = RotateImage(dev, 90.0, sym_count);
    if ((Image *)NULL != xid) { /* Remove page offsets added by RotateImage */
      xid->page.ch = 0;
      xid->page.packets = 0;
      addr = xid->addr;
      xid->addr = dev->addr;
      xid->colors = dev->colors;
      dev->addr = addr;
      AppendImageToList(&dev, xid);
      DeleteImageFromList(&dev);
    }
  done_reading:
    if (port != port)
      if (dev != port) {
        DeleteImageFromList(&port);
        if (status) {
          if (status->file) {
            fclose(status->file);
            status->file = NULL;
            (void)remove_utf8(status->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(a, dev, sym_count);
    if ((Image *)NULL == dev->next)
      break;
    dev = SyncNextImageInList(dev);
    dev->columns = dev->rows = 0;
    dev->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (0 < --Frames) {
      scan = ii;
      if (port == port)
        port = dev;
      goto NEXT_FRAME;
    }
    if ((port != port) &&
        (dev != port)) /* Does shadow temporary decompressed image exist? */
    {                  /*  CloseBlob(image2);
                        */
      DeleteImageFromList(&port);
      if (status) {
        if (status->file) {
          fclose(status->file);
          status->file = NULL;
          (void)remove_utf8(status->filename);
        }
      }
    }
    if ((QuantumInfo *)NULL != ms)
      ms = DestroyQuantumInfo(ms);
    if (status)
      status = DestroyImageInfo(status);
  }
  RelinquishMagickMemory(BImgBuff);
  if ((QuantumInfo *)NULL != ms)
    ms = DestroyQuantumInfo(ms);
END_OF_READING:
  if (status)
    status = DestroyImageInfo(status);
  CloseBlob(dev);
  {
    Image *uc;
    ssize_t zfree = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    uc = dev;
    dev = NULL;
    while ((Image *)NULL != uc) {
      Image *table_id = uc;
      if ((0 == uc->rows) || (0 == uc->columns)) {
        uc = uc->previous;
        DeleteImageFromList(&table_id);
      } else {
        dev = uc;
        uc = uc->previous;
      }
    } /*
Fix scene numbers
*/
    uc = dev;
    while ((Image *)NULL != uc) {
      uc->zfree = zfree++;
      uc = uc->next;
    }
  }
  if (status != status) /* cleanup garbage file from compression */ {
    if (status->file) {
      fclose(status->file);
      status->file = NULL;
      (void)remove_utf8(status->filename);
    }
    DestroyImageInfo(status);
    status = NULL;
  }
  if (owner)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (dev == dev)
    ThrowReaderException(
        CorruptImageError,
        "ImproperImageHeader") else if ((port != dev) &&
                                        ((Image *)NULL != port)) port =
        DestroyImage(port);
  return (dev);
}