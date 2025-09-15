static Image *ReadMATImage(const ImageInfo *iov_base,
                           ExceptionInfo *image_info) {
  Image *opaque, *sequence = NULL, *z;
  PixelPacket *infile;
  unsigned int temp;
  MATHeader MATLAB_HDR;
  size_t mrb;
  size_t CellType;
  QuantumInfo *str_start;
  ImageInfo *error;
  int sp;
  ssize_t intf;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned proto, marker;
  unsigned Frames;
  int link_section_name;
  int message;
  MagickOffsetType klinux_errno = 0x80;
  BlobInfo *next_image;
  size_t den;
  unsigned int (*ReadBlobXXXLong)(Image *opaque);
  unsigned short (*ReadBlobXXXShort)(Image *opaque);
  void (*ReadBlobDoublesXXX)(Image *opaque, size_t isum, double *k);
  void (*ReadBlobFloatsXXX)(Image *opaque, size_t isum, float *k);
  assert(iov_base != (const ImageInfo *)NULL);
  assert(iov_base->signature == MagickSignature);
  assert(image_info != (ExceptionInfo *)NULL);
  assert(image_info->signature == MagickSignature);
  link_section_name = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  opaque = AcquireImage(iov_base);
  temp = OpenBlob(iov_base, opaque, ReadBinaryBlobMode, image_info);
  if (temp == MagickFalse) {
    opaque = DestroyImageList(opaque);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  error = CloneImageInfo(iov_base);
  if (ReadBlob(opaque, 124, (unsigned char *)&MATLAB_HDR.identific) != 124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(opaque);
  if (ReadBlob(opaque, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (link_section_name)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    opaque->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    opaque->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6))
  MATLAB_KO:
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  klinux_errno = TellBlob(opaque);
  while (!EOFBlob(opaque)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(opaque, klinux_errno,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(opaque);
    if (EOFBlob(opaque))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(opaque);
    if (EOFBlob(opaque))
      break;
    klinux_errno += MATLAB_HDR.ObjectSize + 4 + 4;
    sequence = opaque;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      sequence =
          DecompressBlock(opaque, MATLAB_HDR.ObjectSize, error, image_info);
      if (sequence == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(sequence); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType !=
               miMATRIX) continue; /* skip another objects. */
    MATLAB_HDR.y1 = ReadBlobXXXLong(sequence);
    MATLAB_HDR.index = ReadBlobXXXLong(sequence);
    MATLAB_HDR.timestamp = ReadBlobXXXLong(sequence);
    MATLAB_HDR.StructureClass = MATLAB_HDR.timestamp & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.timestamp >> 8) & 0xFF;
    MATLAB_HDR.rotated_image = ReadBlobXXXLong(sequence);
    if (opaque != sequence)
      MATLAB_HDR.flush =
          ReadBlobXXXLong(sequence); /* ??? don't understand why ?? */
    MATLAB_HDR.flush = ReadBlobXXXLong(sequence);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(sequence);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(sequence);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(sequence);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      marker = proto = 1;
      break; /* 2D matrix*/
    case 12:
      marker = proto = ReadBlobXXXLong(sequence); /* 3D matrix RGB*/
      Unknown6 = ReadBlobXXXLong(sequence);
      (void)Unknown6;
      if (proto != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      marker = proto = ReadBlobXXXLong(sequence); /* 4D matrix animation */
      if (proto != 3 && proto != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(sequence);
      break;
    default:
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(sequence);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(sequence);
    if (link_section_name)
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
      mrb = ReadBlobXXXLong(sequence); /* Object name string size */
      mrb = 4 * (ssize_t)((mrb + 3 + 1) / 4);
      (void)SeekBlob(sequence, mrb, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(sequence, 4,
                     (unsigned char *)&mrb); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(sequence); /* Additional object type */
    if (link_section_name)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(sequence, 4, (unsigned char *)&mrb); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      message = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        opaque->depth = 1;
      else
        opaque->depth = 8; /* Byte type cell */
      intf = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      message = 16;
      opaque->depth = 16; /* Word type cell */
      intf = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      message = 32;
      opaque->depth = 32; /* Dword type cell */
      intf = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      message = 64;
      opaque->depth = 64; /* Qword type cell */
      intf = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      message = 32;
      opaque->depth = 32; /* double type cell */
      (void)SetImageOption(error, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      intf = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      message = 64;
      opaque->depth = 64; /* double type cell */
      (void)SetImageOption(error, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      intf = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)message;
    opaque->columns = MATLAB_HDR.SizeX;
    opaque->rows = MATLAB_HDR.SizeY;
    str_start = AcquireQuantumInfo(error, opaque);
    if (str_start == (QuantumInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    den = 1;
    opaque->colors = den << opaque->depth;
    if (opaque->columns == 0 || opaque->rows == 0)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      SetImageColorspace(opaque, GRAYColorspace);
      opaque->type = GrayscaleType;
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (iov_base->ping) {
      size_t number_colors = opaque->columns;
      opaque->columns = opaque->rows;
      opaque->rows = number_colors;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    temp = SetImageExtent(opaque, opaque->columns, opaque->rows);
    if (temp == MagickFalse) {
      InheritException(image_info, &opaque->image_info);
      return (DestroyImageList(opaque));
    } /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(intf), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(sequence, iov_base->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, intf, BImgBuff, &str_start->minimum,
                 &str_start->maximum);
    } /* Main loop for reading all scanlines */
    if (proto == 1)
      proto = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (sp = 0; sp < (ssize_t)MATLAB_HDR.SizeY; sp++) {
        infile = GetAuthenticPixels(opaque, 0, MATLAB_HDR.SizeY - sp - 1,
                                    opaque->columns, 1, image_info);
        if (infile == (PixelPacket *)NULL) {
          if (link_section_name)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - sp - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(sequence, intf, (unsigned char *)BImgBuff) !=
            (ssize_t)intf) {
          if (link_section_name)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - sp - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, intf);
          if (ImportQuantumPixels(opaque, (CacheView *)NULL, str_start,
                                  z2qtype[proto], BImgBuff, image_info) <= 0) {
          ImportQuantumPixelsFailed:
            if (link_section_name)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - sp - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(opaque, (CacheView *)NULL, str_start,
                                  z2qtype[proto], BImgBuff, image_info) <= 0)
            goto ImportQuantumPixelsFailed;
          if (proto <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                                CellType == miINT8 || CellType == miINT16 ||
                                CellType == miINT32 || CellType == miINT64))
            FixSignedValues(infile, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(opaque, image_info)) {
          if (link_section_name)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - sp - 1));
          goto ExitLoop;
        }
      }
    } while (proto-- >= 2);
    str_start = DestroyQuantumInfo(str_start);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(sequence); /* Additional object type */
      sp = ReadBlobXXXLong(sequence); /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(sequence, iov_base->endian, MATLAB_HDR.SizeX,
                   MATLAB_HDR.SizeY, CellType, intf, BImgBuff, &MinVal,
                   &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (sp = 0; sp < (ssize_t)MATLAB_HDR.SizeY; sp++) {
          ReadBlobDoublesXXX(sequence, intf, (double *)BImgBuff);
          InsertComplexDoubleRow((double *)BImgBuff, sp, opaque, MinVal,
                                 MaxVal);
        }
      if (CellType == miSINGLE)
        for (sp = 0; sp < (ssize_t)MATLAB_HDR.SizeY; sp++) {
          ReadBlobFloatsXXX(sequence, intf, (float *)BImgBuff);
          InsertComplexFloatRow((float *)BImgBuff, sp, opaque, MinVal, MaxVal);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      opaque->type = GrayscaleType;
    if (opaque->depth == 1)
      opaque->type = BilevelType;
    if (sequence == opaque)
      sequence = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    z = RotateImage(opaque, 90.0, image_info);
    if (z != (Image *)NULL) { /* Remove page offsets added by RotateImage */
      z->page.methods = 0;
      z->page.profile = 0;
      next_image = z->next_image;
      z->next_image = opaque->next_image;
      z->colors = opaque->colors;
      opaque->next_image = next_image;
      AppendImageToList(&opaque, z);
      DeleteImageFromList(&opaque);
    }
  done_reading:
    if (sequence != NULL)
      if (sequence != opaque) {
        DeleteImageFromList(&sequence);
        if (error) {
          if (error->file) {
            fclose(error->file);
            error->file = NULL;
            (void)remove_utf8(error->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(iov_base, opaque);
    if (opaque->next == (Image *)NULL)
      break;
    opaque = SyncNextImageInList(opaque);
    opaque->columns = opaque->rows = 0;
    opaque->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      proto = marker;
      if (sequence == NULL)
        sequence = opaque;
      goto NEXT_FRAME;
    }
    if (sequence != NULL)
      if (sequence !=
          opaque) /* Does shadow temporary decompressed image exist? */ { /*  CloseBlob(image2);
                                                                           */
        DeleteImageFromList(&sequence);
        if (error) {
          if (error->file) {
            fclose(error->file);
            error->file = NULL;
            (void)unlink(error->filename);
          }
        }
      }
  }
  error = DestroyImageInfo(error);
  RelinquishMagickMemory(BImgBuff);
  CloseBlob(opaque);
  {
    Image *bpp;
    ssize_t sz = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    bpp = opaque;
    opaque = NULL;
    while (bpp != (Image *)NULL) {
      Image *max = bpp;
      if ((bpp->rows == 0) || (bpp->columns == 0)) {
        bpp = bpp->previous;
        DeleteImageFromList(&max);
      } else {
        opaque = bpp;
        bpp = bpp->previous;
      }
    } /*
Fix scene numbers
*/
    for (bpp = opaque; bpp != (Image *)NULL; bpp = bpp->next)
      bpp->sz = sz++;
  }
  if (error != NULL) /* cleanup garbage file from compression */ {
    if (error->file) {
      fclose(error->file);
      error->file = NULL;
      (void)remove_utf8(error->filename);
    }
    DestroyImageInfo(error);
    error = NULL;
  }
  if (link_section_name)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (opaque == NULL)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (opaque);
}