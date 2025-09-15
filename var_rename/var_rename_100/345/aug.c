static Image *ReadMATImage(const ImageInfo *tile, ExceptionInfo *results) {
  Image *unpack_streams, *sbuf = NULL, *copy;
  PixelPacket *mem;
  unsigned int test;
  MATHeader MATLAB_HDR;
  size_t infile;
  size_t CellType;
  QuantumInfo *quantum_type;
  ImageInfo *p;
  int intf;
  ssize_t rpy;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned buf_len, rq_nvec;
  unsigned Frames;
  int flush;
  int page;
  MagickOffsetType config = 0x80;
  BlobInfo *size;
  size_t key;
  unsigned int (*ReadBlobXXXLong)(Image *unpack_streams);
  unsigned short (*ReadBlobXXXShort)(Image *unpack_streams);
  void (*ReadBlobDoublesXXX)(Image *unpack_streams, size_t marker, double *y0);
  void (*ReadBlobFloatsXXX)(Image *unpack_streams, size_t marker, float *y0);
  assert(tile != (const ImageInfo *)NULL);
  assert(tile->signature == MagickSignature);
  assert(results != (ExceptionInfo *)NULL);
  assert(results->signature == MagickSignature);
  flush = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  unpack_streams = AcquireImage(tile);
  test = OpenBlob(tile, unpack_streams, ReadBinaryBlobMode, results);
  if (test == MagickFalse) {
    unpack_streams = DestroyImageList(unpack_streams);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  p = CloneImageInfo(tile);
  if (ReadBlob(unpack_streams, 124, (unsigned char *)&MATLAB_HDR.identific) !=
      124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(unpack_streams);
  if (ReadBlob(unpack_streams, 2,
               (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (flush)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    unpack_streams->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    unpack_streams->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6))
  MATLAB_KO:
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  config = TellBlob(unpack_streams);
  while (!EOFBlob(unpack_streams)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(unpack_streams, config,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(unpack_streams);
    if (EOFBlob(unpack_streams))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(unpack_streams);
    if (EOFBlob(unpack_streams))
      break;
    config += MATLAB_HDR.ObjectSize + 4 + 4;
    sbuf = unpack_streams;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      sbuf = DecompressBlock(unpack_streams, MATLAB_HDR.ObjectSize, p, results);
      if (sbuf == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(sbuf); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType !=
               miMATRIX) continue; /* skip another objects. */
    MATLAB_HDR.last = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.pchg = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.max_value = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.StructureClass = MATLAB_HDR.max_value & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.max_value >> 8) & 0xFF;
    MATLAB_HDR.byte = ReadBlobXXXLong(sbuf);
    if (unpack_streams != sbuf)
      MATLAB_HDR.planes =
          ReadBlobXXXLong(sbuf); /* ??? don't understand why ?? */
    MATLAB_HDR.planes = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(sbuf);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(sbuf);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      rq_nvec = buf_len = 1;
      break; /* 2D matrix*/
    case 12:
      rq_nvec = buf_len = ReadBlobXXXLong(sbuf); /* 3D matrix RGB*/
      Unknown6 = ReadBlobXXXLong(sbuf);
      (void)Unknown6;
      if (buf_len != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      rq_nvec = buf_len = ReadBlobXXXLong(sbuf); /* 4D matrix animation */
      if (buf_len != 3 && buf_len != 1)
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
    if (flush)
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
      infile = ReadBlobXXXLong(sbuf); /* Object name string size */
      infile = 4 * (ssize_t)((infile + 3 + 1) / 4);
      (void)SeekBlob(sbuf, infile, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(sbuf, 4,
                     (unsigned char *)&infile); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(sbuf); /* Additional object type */
    if (flush)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(sbuf, 4, (unsigned char *)&infile); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      page = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        unpack_streams->depth = 1;
      else
        unpack_streams->depth = 8; /* Byte type cell */
      rpy = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      page = 16;
      unpack_streams->depth = 16; /* Word type cell */
      rpy = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      page = 32;
      unpack_streams->depth = 32; /* Dword type cell */
      rpy = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      page = 64;
      unpack_streams->depth = 64; /* Qword type cell */
      rpy = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      page = 32;
      unpack_streams->depth = 32; /* double type cell */
      (void)SetImageOption(p, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      rpy = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      page = 64;
      unpack_streams->depth = 64; /* double type cell */
      (void)SetImageOption(p, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      rpy = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)page;
    unpack_streams->columns = MATLAB_HDR.SizeX;
    unpack_streams->rows = MATLAB_HDR.SizeY;
    quantum_type = AcquireQuantumInfo(p, unpack_streams);
    if (quantum_type == (QuantumInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    key = 1;
    unpack_streams->colors = key << unpack_streams->depth;
    if (unpack_streams->columns == 0 || unpack_streams->rows == 0)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      SetImageColorspace(unpack_streams, GRAYColorspace);
      unpack_streams->type = GrayscaleType;
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (tile->ping) {
      size_t rlvlno = unpack_streams->columns;
      unpack_streams->columns = unpack_streams->rows;
      unpack_streams->rows = rlvlno;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    test = SetImageExtent(unpack_streams, unpack_streams->columns,
                          unpack_streams->rows);
    if (test == MagickFalse) {
      InheritException(results, &unpack_streams->results);
      return (DestroyImageList(unpack_streams));
    } /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(rpy), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(sbuf, tile->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, rpy, BImgBuff, &quantum_type->minimum,
                 &quantum_type->maximum);
    } /* Main loop for reading all scanlines */
    if (buf_len == 1)
      buf_len = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (intf = 0; intf < (ssize_t)MATLAB_HDR.SizeY; intf++) {
        mem = GetAuthenticPixels(unpack_streams, 0, MATLAB_HDR.SizeY - intf - 1,
                                 unpack_streams->columns, 1, results);
        if (mem == (PixelPacket *)NULL) {
          if (flush)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - intf - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(sbuf, rpy, (unsigned char *)BImgBuff) != (ssize_t)rpy) {
          if (flush)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - intf - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, rpy);
          if (ImportQuantumPixels(unpack_streams, (CacheView *)NULL,
                                  quantum_type, z2qtype[buf_len], BImgBuff,
                                  results) <= 0) {
          ImportQuantumPixelsFailed:
            if (flush)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - intf - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(unpack_streams, (CacheView *)NULL,
                                  quantum_type, z2qtype[buf_len], BImgBuff,
                                  results) <= 0)
            goto ImportQuantumPixelsFailed;
          if (buf_len <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                                  CellType == miINT8 || CellType == miINT16 ||
                                  CellType == miINT32 || CellType == miINT64))
            FixSignedValues(mem, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(unpack_streams, results)) {
          if (flush)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - intf - 1));
          goto ExitLoop;
        }
      }
    } while (buf_len-- >= 2);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(sbuf); /* Additional object type */
      intf = ReadBlobXXXLong(sbuf);     /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(sbuf, tile->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                   CellType, rpy, BImgBuff, &MinVal, &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (intf = 0; intf < (ssize_t)MATLAB_HDR.SizeY; intf++) {
          ReadBlobDoublesXXX(sbuf, rpy, (double *)BImgBuff);
          InsertComplexDoubleRow((double *)BImgBuff, intf, unpack_streams,
                                 MinVal, MaxVal);
        }
      if (CellType == miSINGLE)
        for (intf = 0; intf < (ssize_t)MATLAB_HDR.SizeY; intf++) {
          ReadBlobFloatsXXX(sbuf, rpy, (float *)BImgBuff);
          InsertComplexFloatRow((float *)BImgBuff, intf, unpack_streams, MinVal,
                                MaxVal);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      unpack_streams->type = GrayscaleType;
    if (unpack_streams->depth == 1)
      unpack_streams->type = BilevelType;
    if (sbuf == unpack_streams)
      sbuf = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    copy = RotateImage(unpack_streams, 90.0, results);
    if (copy != (Image *)NULL) { /* Remove page offsets added by RotateImage */
      copy->page.tail = 0;
      copy->page.max = 0;
      size = copy->size;
      copy->size = unpack_streams->size;
      copy->colors = unpack_streams->colors;
      unpack_streams->size = size;
      AppendImageToList(&unpack_streams, copy);
      DeleteImageFromList(&unpack_streams);
    }
  done_reading:
    if (sbuf != NULL)
      if (sbuf != unpack_streams) {
        DeleteImageFromList(&sbuf);
        if (p) {
          if (p->file) {
            fclose(p->file);
            p->file = NULL;
            (void)remove_utf8(p->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(tile, unpack_streams);
    if (unpack_streams->next == (Image *)NULL)
      break;
    unpack_streams = SyncNextImageInList(unpack_streams);
    unpack_streams->columns = unpack_streams->rows = 0;
    unpack_streams->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      buf_len = rq_nvec;
      if (sbuf == NULL)
        sbuf = unpack_streams;
      goto NEXT_FRAME;
    }
    if (sbuf != NULL)
      if (sbuf !=
          unpack_streams) /* Does shadow temporary decompressed image exist? */
      {                   /*  CloseBlob(image2); */
        DeleteImageFromList(&sbuf);
        if (p) {
          if (p->file) {
            fclose(p->file);
            p->file = NULL;
            (void)unlink(p->filename);
          }
        }
      }
  }
  p = DestroyImageInfo(p);
  RelinquishMagickMemory(BImgBuff);
  CloseBlob(unpack_streams);
  {
    Image *traits;
    ssize_t packet = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    traits = unpack_streams;
    unpack_streams = NULL;
    while (traits != (Image *)NULL) {
      Image *stack = traits;
      if ((traits->rows == 0) || (traits->columns == 0)) {
        traits = traits->previous;
        DeleteImageFromList(&stack);
      } else {
        unpack_streams = traits;
        traits = traits->previous;
      }
    } /*
Fix scene numbers
*/
    for (traits = unpack_streams; traits != (Image *)NULL;
         traits = traits->next)
      traits->packet = packet++;
  }
  if (p != NULL) /* cleanup garbage file from compression */ {
    if (p->file) {
      fclose(p->file);
      p->file = NULL;
      (void)remove_utf8(p->filename);
    }
    DestroyImageInfo(p);
    p = NULL;
  }
  if (flush)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (unpack_streams == NULL)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (unpack_streams);
}