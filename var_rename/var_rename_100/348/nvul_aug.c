static Image *ReadMATImage(const ImageInfo *bin, ExceptionInfo *err) {
  Image *pc, *prog = NULL, *l_tcp;
  register Quantum *vstart;
  unsigned int e_shnum;
  MATHeader MATLAB_HDR;
  size_t channel;
  size_t CellType;
  QuantumInfo *pin;
  ImageInfo *block;
  int prefix;
  ssize_t sbuf;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned alpha, sc;
  unsigned Frames;
  int scanline;
  int temp;
  MagickOffsetType parameters = 0x80;
  BlobInfo *proc;
  size_t needle;
  unsigned int (*ReadBlobXXXLong)(Image *pc);
  unsigned short (*ReadBlobXXXShort)(Image *pc);
  void (*ReadBlobDoublesXXX)(Image *pc, size_t unique_file, double *tv);
  void (*ReadBlobFloatsXXX)(Image *pc, size_t unique_file, float *tv);
  assert(bin != (const ImageInfo *)NULL);
  assert(bin->signature == MagickCoreSignature);
  assert(err != (ExceptionInfo *)NULL);
  assert(err->signature == MagickCoreSignature);
  scanline = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  pc = AcquireImage(bin, err);
  e_shnum = OpenBlob(bin, pc, ReadBinaryBlobMode, err);
  if (e_shnum == MagickFalse) {
    pc = DestroyImageList(pc);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  pin = (QuantumInfo *)NULL;
  block = (ImageInfo *)NULL;
  if (ReadBlob(pc, 124, (unsigned char *)&MATLAB_HDR.identific) != 124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6) != 0) {
    prog = ReadMATImageV4(bin, pc, err);
    if (prog == NULL)
      goto MATLAB_KO;
    pc = prog;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(pc);
  if (ReadBlob(pc, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (scanline)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    pc->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    pc->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((pc != prog) && (prog != (Image *)NULL))
      prog = DestroyImage(prog);
    if (block != (ImageInfo *)NULL)
      block = DestroyImageInfo(block);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  parameters = TellBlob(pc);
  while (!EOFBlob(pc)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(pc, parameters,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(pc);
    if (EOFBlob(pc))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(pc);
    if (EOFBlob(pc))
      break;
    if ((MagickSizeType)(MATLAB_HDR.ObjectSize + parameters) > GetBlobSize(pc))
      goto MATLAB_KO;
    parameters += MATLAB_HDR.ObjectSize + 4 + 4;
    block = CloneImageInfo(bin);
    prog = pc;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      prog = decompress_block(pc, &MATLAB_HDR.ObjectSize, block, err);
      if (prog == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(prog); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType != miMATRIX) {
      block = DestroyImageInfo(block);
      continue; /* skip another objects. */
    }
    MATLAB_HDR.buf_size = ReadBlobXXXLong(prog);
    MATLAB_HDR.rq_nvec = ReadBlobXXXLong(prog);
    MATLAB_HDR.separate = ReadBlobXXXLong(prog);
    MATLAB_HDR.StructureClass = MATLAB_HDR.separate & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.separate >> 8) & 0xFF;
    MATLAB_HDR.indexes = ReadBlobXXXLong(prog);
    if (pc != prog)
      MATLAB_HDR.buffer =
          ReadBlobXXXLong(prog); /* ??? don't understand why ?? */
    MATLAB_HDR.buffer = ReadBlobXXXLong(prog);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(prog);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(prog);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(prog);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      sc = alpha = 1;
      break; /* 2D matrix*/
    case 12:
      sc = alpha = ReadBlobXXXLong(prog); /* 3D matrix RGB*/
      (void)ReadBlobXXXLong(prog);
      if (alpha != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      sc = alpha = ReadBlobXXXLong(prog); /* 4D matrix animation */
      if (alpha != 3 && alpha != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(prog);
      if (Frames == 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      break;
    default:
      if (block != (ImageInfo *)NULL)
        block = DestroyImageInfo(block);
      if ((pc != prog) && (prog != (Image *)NULL))
        prog = DestroyImage(prog);
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(prog);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(prog);
    if (scanline)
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
      channel = ReadBlobXXXLong(prog); /* Object name string size */
      channel = 4 * (ssize_t)((channel + 3 + 1) / 4);
      (void)SeekBlob(prog, channel, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(prog, 4,
                     (unsigned char *)&channel); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(prog); /* Additional object type */
    if (scanline)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(prog, 4, (unsigned char *)&channel); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      temp = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        pc->depth = 1;
      else
        pc->depth = 8; /* Byte type cell */
      sbuf = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      temp = 16;
      pc->depth = 16; /* Word type cell */
      sbuf = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      temp = 32;
      pc->depth = 32; /* Dword type cell */
      sbuf = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      temp = 64;
      pc->depth = 64; /* Qword type cell */
      sbuf = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      temp = 32;
      pc->depth = 32; /* double type cell */
      (void)SetImageOption(block, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      sbuf = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      temp = 64;
      pc->depth = 64; /* double type cell */
      (void)SetImageOption(block, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      sbuf = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      if ((pc != prog) && (prog != (Image *)NULL))
        prog = DestroyImage(prog);
      if (block)
        block = DestroyImageInfo(block);
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)temp;
    pc->columns = MATLAB_HDR.SizeX;
    pc->rows = MATLAB_HDR.SizeY;
    needle = 1;
    pc->colors = needle << pc->depth;
    if (pc->columns == 0 || pc->rows == 0)
      goto MATLAB_KO;
    if ((unsigned long)sbuf * MATLAB_HDR.SizeY > MATLAB_HDR.ObjectSize)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      pc->type = GrayscaleType;
      SetImageColorspace(pc, GRAYColorspace, err);
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (bin->ping) {
      size_t skb = pc->columns;
      pc->columns = pc->rows;
      pc->rows = skb;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    e_shnum = SetImageExtent(pc, pc->columns, pc->rows, err);
    if (e_shnum == MagickFalse) {
      if ((pc != prog) && (prog != (Image *)NULL))
        prog = DestroyImage(prog);
      return (DestroyImageList(pc));
    }
    pin = AcquireQuantumInfo(block, pc);
    if (pin == (QuantumInfo *)NULL)
      ThrowReaderException(
          ResourceLimitError,
          "MemoryAllocationFailed"); /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(sbuf), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(BImgBuff, 0, sbuf * sizeof(double));
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(prog, bin->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, sbuf, BImgBuff, &pin->minimum, &pin->maximum);
    } /* Main loop for reading all scanlines */
    if (alpha == 1)
      alpha = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (prefix = 0; prefix < (ssize_t)MATLAB_HDR.SizeY; prefix++) {
        vstart = GetAuthenticPixels(pc, 0, MATLAB_HDR.SizeY - prefix - 1,
                                    pc->columns, 1, err);
        if (vstart == (Quantum *)NULL) {
          if (scanline)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - prefix - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(prog, sbuf, (unsigned char *)BImgBuff) != (ssize_t)sbuf) {
          if (scanline)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - prefix - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, sbuf);
          if (ImportQuantumPixels(pc, (CacheView *)NULL, pin, z2qtype[alpha],
                                  BImgBuff, err) <= 0) {
          ImportQuantumPixelsFailed:
            if (scanline)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - prefix - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(pc, (CacheView *)NULL, pin, z2qtype[alpha],
                                  BImgBuff, err) <= 0)
            goto ImportQuantumPixelsFailed;
          if (alpha <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                                CellType == miINT8 || CellType == miINT16 ||
                                CellType == miINT32 || CellType == miINT64))
            FixSignedValues(pc, vstart, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(pc, err)) {
          if (scanline)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - prefix - 1));
          goto ExitLoop;
        }
      }
    } while (alpha-- >= 2);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(prog); /* Additional object type */
      prefix = ReadBlobXXXLong(prog);   /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(prog, bin->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                   CellType, sbuf, BImgBuff, &MinVal, &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (prefix = 0; prefix < (ssize_t)MATLAB_HDR.SizeY; prefix++) {
          ReadBlobDoublesXXX(prog, sbuf, (double *)BImgBuff);
          InsertComplexDoubleRow(pc, (double *)BImgBuff, prefix, MinVal, MaxVal,
                                 err);
        }
      if (CellType == miSINGLE)
        for (prefix = 0; prefix < (ssize_t)MATLAB_HDR.SizeY; prefix++) {
          ReadBlobFloatsXXX(prog, sbuf, (float *)BImgBuff);
          InsertComplexFloatRow(pc, (float *)BImgBuff, prefix, MinVal, MaxVal,
                                err);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      pc->type = GrayscaleType;
    if (pc->depth == 1)
      pc->type = BilevelType;
    if (prog == pc)
      prog = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    l_tcp = RotateImage(pc, 90.0, err);
    if (l_tcp != (Image *)NULL) { /* Remove page offsets added by RotateImage */
      l_tcp->page.avail_out = 0;
      l_tcp->page.tc = 0;
      proc = l_tcp->proc;
      l_tcp->proc = pc->proc;
      l_tcp->colors = pc->colors;
      pc->proc = proc;
      AppendImageToList(&pc, l_tcp);
      DeleteImageFromList(&pc);
    }
  done_reading:
    if (prog != NULL)
      if (prog != pc) {
        DeleteImageFromList(&prog);
        if (block) {
          if (block->file) {
            fclose(block->file);
            block->file = NULL;
            (void)remove_utf8(block->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(bin, pc, err);
    if (pc->next == (Image *)NULL)
      break;
    pc = SyncNextImageInList(pc);
    pc->columns = pc->rows = 0;
    pc->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      alpha = sc;
      if (prog == NULL)
        prog = pc;
      goto NEXT_FRAME;
    }
    if ((prog != NULL) &&
        (prog !=
         pc)) /* Does shadow temporary decompressed image exist? */ { /*  CloseBlob(image2);
                                                                       */
      DeleteImageFromList(&prog);
      if (block) {
        if (block->file) {
          fclose(block->file);
          block->file = NULL;
          (void)remove_utf8(block->filename);
        }
      }
    }
    if (pin != (QuantumInfo *)NULL)
      pin = DestroyQuantumInfo(pin);
    if (block)
      block = DestroyImageInfo(block);
  }
  RelinquishMagickMemory(BImgBuff);
  if (pin != (QuantumInfo *)NULL)
    pin = DestroyQuantumInfo(pin);
END_OF_READING:
  CloseBlob(pc);
  {
    Image *position;
    ssize_t attr = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    position = pc;
    pc = NULL;
    while (position != (Image *)NULL) {
      Image *ns = position;
      if ((position->rows == 0) || (position->columns == 0)) {
        position = position->previous;
        if (ns == prog)
          prog = (Image *)NULL;
        DeleteImageFromList(&ns);
      } else {
        pc = position;
        position = position->previous;
      }
    } /*
Fix scene numbers
*/
    for (position = pc; position != (Image *)NULL; position = position->next)
      position->attr = attr++;
  }
  if (block != NULL) /* cleanup garbage file from compression */ {
    if (block->file) {
      fclose(block->file);
      block->file = NULL;
      (void)remove_utf8(block->filename);
    }
    DestroyImageInfo(block);
    block = NULL;
  }
  if (scanline)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (pc == NULL)
    ThrowReaderException(
        CorruptImageError,
        "ImproperImageHeader") else if ((pc != prog) && (prog != (Image *)NULL))
        prog = DestroyImage(prog);
  return (pc);
}