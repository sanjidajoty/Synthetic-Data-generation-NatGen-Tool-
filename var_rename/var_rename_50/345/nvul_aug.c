static Image *ReadMATImage(const ImageInfo *image_info, ExceptionInfo *infile) {
  Image *intf, *image2 = NULL, *rotated_image;
  PixelPacket *to;
  unsigned int file_size;
  MATHeader MATLAB_HDR;
  size_t pmt;
  size_t CellType;
  QuantumInfo *quantum_type;
  ImageInfo *clone_info;
  int pb;
  ssize_t status;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  size_t Unknown6;
  unsigned z, filename;
  unsigned Frames;
  int logging;
  int sample_size;
  MagickOffsetType filepos = 0x80;
  BlobInfo *message;
  size_t one;
  unsigned int (*ReadBlobXXXLong)(Image *intf);
  unsigned short (*ReadBlobXXXShort)(Image *intf);
  void (*ReadBlobDoublesXXX)(Image *intf, size_t len, double *data);
  void (*ReadBlobFloatsXXX)(Image *intf, size_t len, float *data);
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickSignature);
  assert(infile != (ExceptionInfo *)NULL);
  assert(infile->signature == MagickSignature);
  logging = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  intf = AcquireImage(image_info);
  file_size = OpenBlob(image_info, intf, ReadBinaryBlobMode, infile);
  if (file_size == MagickFalse) {
    intf = DestroyImageList(intf);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  clone_info = CloneImageInfo(image_info);
  if (ReadBlob(intf, 124, (unsigned char *)&MATLAB_HDR.identific) != 124)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  MATLAB_HDR.Version = ReadBlobLSBShort(intf);
  if (ReadBlob(intf, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator) != 2)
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
    intf->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    intf->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6))
  MATLAB_KO:
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  filepos = TellBlob(intf);
  while (!EOFBlob(intf)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(intf, filepos,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(intf);
    if (EOFBlob(intf))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(intf);
    if (EOFBlob(intf))
      break;
    filepos += MATLAB_HDR.ObjectSize + 4 + 4;
    image2 = intf;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (MATLAB_HDR.DataType ==
                                              miCOMPRESSED) {
      image2 = DecompressBlock(intf, MATLAB_HDR.ObjectSize, clone_info, infile);
      if (image2 == NULL)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(image2); /* replace compressed object type. */
    }
#endif if (MATLAB_HDR.DataType !=
               miMATRIX) continue; /* skip another objects. */
    MATLAB_HDR.params = ReadBlobXXXLong(image2);
    MATLAB_HDR.unknown2 = ReadBlobXXXLong(image2);
    MATLAB_HDR.unknown5 = ReadBlobXXXLong(image2);
    MATLAB_HDR.StructureClass = MATLAB_HDR.unknown5 & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.unknown5 >> 8) & 0xFF;
    MATLAB_HDR.unknown3 = ReadBlobXXXLong(image2);
    if (intf != image2)
      MATLAB_HDR.node =
          ReadBlobXXXLong(image2); /* ??? don't understand why ?? */
    MATLAB_HDR.node = ReadBlobXXXLong(image2);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(image2);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(image2);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(image2);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      filename = z = 1;
      break; /* 2D matrix*/
    case 12:
      filename = z = ReadBlobXXXLong(image2); /* 3D matrix RGB*/
      Unknown6 = ReadBlobXXXLong(image2);
      (void)Unknown6;
      if (z != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      filename = z = ReadBlobXXXLong(image2); /* 4D matrix animation */
      if (z != 3 && z != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(image2);
      break;
    default:
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(image2);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(image2);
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
      pmt = ReadBlobXXXLong(image2); /* Object name string size */
      pmt = 4 * (ssize_t)((pmt + 3 + 1) / 4);
      (void)SeekBlob(image2, pmt, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(image2, 4, (unsigned char *)&pmt); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(image2); /* Additional object type */
    if (logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(image2, 4, (unsigned char *)&pmt); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      sample_size = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        intf->depth = 1;
      else
        intf->depth = 8; /* Byte type cell */
      status = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      sample_size = 16;
      intf->depth = 16; /* Word type cell */
      status = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      sample_size = 32;
      intf->depth = 32; /* Dword type cell */
      status = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      sample_size = 64;
      intf->depth = 64; /* Qword type cell */
      status = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      sample_size = 32;
      intf->depth = 32; /* double type cell */
      (void)SetImageOption(clone_info, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      status = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      sample_size = 64;
      intf->depth = 64; /* double type cell */
      (void)SetImageOption(clone_info, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      status = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)sample_size;
    intf->columns = MATLAB_HDR.SizeX;
    intf->rows = MATLAB_HDR.SizeY;
    quantum_type = AcquireQuantumInfo(clone_info, intf);
    if (quantum_type == (QuantumInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    one = 1;
    intf->colors = one << intf->depth;
    if (intf->columns == 0 || intf->rows == 0)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0)) {
      SetImageColorspace(intf, GRAYColorspace);
      intf->type = GrayscaleType;
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (image_info->ping) {
      size_t temp = intf->columns;
      intf->columns = intf->rows;
      intf->rows = temp;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    file_size = SetImageExtent(intf, intf->columns, intf->rows);
    if (file_size == MagickFalse) {
      InheritException(infile, &intf->infile);
      return (DestroyImageList(intf));
    } /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(status),
        sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    MinVal = 0;
    MaxVal = 0;
    if (CellType == miDOUBLE ||
        CellType == miSINGLE) /* Find Min and Max Values for floats */ {
      CalcMinMax(image2, image_info->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, status, BImgBuff, &quantum_type->minimum,
                 &quantum_type->maximum);
    } /* Main loop for reading all scanlines */
    if (z == 1)
      z = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (pb = 0; pb < (ssize_t)MATLAB_HDR.SizeY; pb++) {
        to = GetAuthenticPixels(intf, 0, MATLAB_HDR.SizeY - pb - 1,
                                intf->columns, 1, infile);
        if (to == (PixelPacket *)NULL) {
          if (logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - pb - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
                                pixels    */
        }
        if (ReadBlob(image2, status, (unsigned char *)BImgBuff) !=
            (ssize_t)status) {
          if (logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - pb - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, status);
          if (ImportQuantumPixels(intf, (CacheView *)NULL, quantum_type,
                                  z2qtype[z], BImgBuff, infile) <= 0) {
          ImportQuantumPixelsFailed:
            if (logging)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - pb - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(intf, (CacheView *)NULL, quantum_type,
                                  z2qtype[z], BImgBuff, infile) <= 0)
            goto ImportQuantumPixelsFailed;
          if (z <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                            CellType == miINT8 || CellType == miINT16 ||
                            CellType == miINT32 || CellType == miINT64))
            FixSignedValues(to, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(intf, infile)) {
          if (logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - pb - 1));
          goto ExitLoop;
        }
      }
    } while (z-- >= 2);
    quantum_type = DestroyQuantumInfo(quantum_type);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(image2); /* Additional object type */
      pb = ReadBlobXXXLong(image2); /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(image2, image_info->endian, MATLAB_HDR.SizeX,
                   MATLAB_HDR.SizeY, CellType, status, BImgBuff, &MinVal,
                   &MaxVal);
      }
      if (CellType == miDOUBLE)
        for (pb = 0; pb < (ssize_t)MATLAB_HDR.SizeY; pb++) {
          ReadBlobDoublesXXX(image2, status, (double *)BImgBuff);
          InsertComplexDoubleRow((double *)BImgBuff, pb, intf, MinVal, MaxVal);
        }
      if (CellType == miSINGLE)
        for (pb = 0; pb < (ssize_t)MATLAB_HDR.SizeY; pb++) {
          ReadBlobFloatsXXX(image2, status, (float *)BImgBuff);
          InsertComplexFloatRow((float *)BImgBuff, pb, intf, MinVal, MaxVal);
        }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((MATLAB_HDR.DimFlag == 8) &&
        ((MATLAB_HDR.StructureFlag & FLAG_COMPLEX) == 0))
      intf->type = GrayscaleType;
    if (intf->depth == 1)
      intf->type = BilevelType;
    if (image2 == intf)
      image2 = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
                                                                   image. */
    rotated_image = RotateImage(intf, 90.0, infile);
    if (rotated_image !=
        (Image *)NULL) { /* Remove page offsets added by RotateImage */
      rotated_image->page.x = 0;
      rotated_image->page.state = 0;
      message = rotated_image->message;
      rotated_image->message = intf->message;
      rotated_image->colors = intf->colors;
      intf->message = message;
      AppendImageToList(&intf, rotated_image);
      DeleteImageFromList(&intf);
    }
  done_reading:
    if (image2 != NULL)
      if (image2 != intf) {
        DeleteImageFromList(&image2);
        if (clone_info) {
          if (clone_info->file) {
            fclose(clone_info->file);
            clone_info->file = NULL;
            (void)remove_utf8(clone_info->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(image_info, intf);
    if (intf->next == (Image *)NULL)
      break;
    intf = SyncNextImageInList(intf);
    intf->columns = intf->rows = 0;
    intf->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (--Frames > 0) {
      z = filename;
      if (image2 == NULL)
        image2 = intf;
      goto NEXT_FRAME;
    }
    if (image2 != NULL)
      if (image2 !=
          intf) /* Does shadow temporary decompressed image exist? */ { /*  CloseBlob(image2);
                                                                         */
        DeleteImageFromList(&image2);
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
  CloseBlob(intf);
  {
    Image *properties;
    ssize_t input = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    properties = intf;
    intf = NULL;
    while (properties != (Image *)NULL) {
      Image *t2 = properties;
      if ((properties->rows == 0) || (properties->columns == 0)) {
        properties = properties->previous;
        DeleteImageFromList(&t2);
      } else {
        intf = properties;
        properties = properties->previous;
      }
    } /*
Fix scene numbers
*/
    for (properties = intf; properties != (Image *)NULL;
         properties = properties->next)
      properties->input = input++;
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
  if (logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (intf == NULL)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  return (intf);
}