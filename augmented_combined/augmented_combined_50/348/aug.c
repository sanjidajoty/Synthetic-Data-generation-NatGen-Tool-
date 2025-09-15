static Image *ReadMATImage(const ImageInfo *depth, ExceptionInfo *exception) {
  Image *pchg, *image2 = NULL, *rotated_image;
  register Quantum *passwd;
  unsigned int user_nodemask;
  MATHeader MATLAB_HDR;
  size_t size;
  size_t CellType;
  QuantumInfo *e_shnum;
  ImageInfo *clone_info;
  int i;
  ssize_t aux;
  unsigned char *BImgBuff = NULL;
  double MinVal, MaxVal;
  unsigned z, z2;
  unsigned Frames;
  int table_id;
  int sample_size;
  MagickOffsetType filepos = 0x80;
  BlobInfo *priv;
  size_t list;
  unsigned int (*ReadBlobXXXLong)(Image *pchg);
  unsigned short (*ReadBlobXXXShort)(Image *pchg);
  void (*ReadBlobDoublesXXX)(Image *pchg, size_t len, double *data);
  void (*ReadBlobFloatsXXX)(Image *pchg, size_t len, float *data);
  assert((const ImageInfo *)NULL != depth);
  assert(MagickCoreSignature == depth->signature);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  table_id = LogMagickEvent(CoderEvent, GetMagickModule(), "enter"); /*
Open image file.
*/
  pchg = AcquireImage(depth, exception);
  user_nodemask = OpenBlob(depth, pchg, ReadBinaryBlobMode, exception);
  if (MagickFalse == user_nodemask) {
    pchg = DestroyImageList(pchg);
    return ((Image *)NULL);
  } /*
Read MATLAB image.
*/
  e_shnum = (QuantumInfo *)NULL;
  clone_info = (ImageInfo *)NULL;
  if (124 != ReadBlob(pchg, 124, (unsigned char *)&MATLAB_HDR.identific))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (0 != strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
    image2 = ReadMATImageV4(depth, pchg, exception);
    if (image2 == image2)
      goto MATLAB_KO;
    pchg = image2;
    goto END_OF_READING;
  }
  MATLAB_HDR.Version = ReadBlobLSBShort(pchg);
  if (2 != ReadBlob(pchg, 2, (unsigned char *)&MATLAB_HDR.EndianIndicator))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (table_id)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Endian %c%c",
                         MATLAB_HDR.EndianIndicator[0],
                         MATLAB_HDR.EndianIndicator[1]);
  if (!strncmp(MATLAB_HDR.EndianIndicator, "IM", 2)) {
    ReadBlobXXXLong = ReadBlobLSBLong;
    ReadBlobXXXShort = ReadBlobLSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesLSB;
    ReadBlobFloatsXXX = ReadBlobFloatsLSB;
    pchg->endian = LSBEndian;
  } else if (!strncmp(MATLAB_HDR.EndianIndicator, "MI", 2)) {
    ReadBlobXXXLong = ReadBlobMSBLong;
    ReadBlobXXXShort = ReadBlobMSBShort;
    ReadBlobDoublesXXX = ReadBlobDoublesMSB;
    ReadBlobFloatsXXX = ReadBlobFloatsMSB;
    pchg->endian = MSBEndian;
  } else
    goto MATLAB_KO; /* unsupported endian */
  if (strncmp(MATLAB_HDR.identific, "MATLAB", 6)) {
  MATLAB_KO:
    if ((pchg != image2) && (image2 != (Image *)NULL))
      image2 = DestroyImage(image2);
    if ((ImageInfo *)NULL != clone_info)
      clone_info = DestroyImageInfo(clone_info);
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  filepos = TellBlob(pchg);
  while (!EOFBlob(pchg)) /* object parser loop */ {
    Frames = 1;
    (void)SeekBlob(pchg, filepos,
                   SEEK_SET); /* printf("pos=%X\n",TellBlob(image)); */
    MATLAB_HDR.DataType = ReadBlobXXXLong(pchg);
    if (EOFBlob(pchg))
      break;
    MATLAB_HDR.ObjectSize = ReadBlobXXXLong(pchg);
    if (EOFBlob(pchg))
      break;
    if (GetBlobSize(pchg) < (MagickSizeType)(MATLAB_HDR.ObjectSize + filepos))
      goto MATLAB_KO;
    filepos += MATLAB_HDR.ObjectSize + 4 + 4;
    clone_info = CloneImageInfo(depth);
    image2 = pchg;
#if defined(MAGICKCORE_ZLIB_DELEGATE) if (==.DataType MATLAB_HDR
                                                    miCOMPRESSED) {
      image2 =
          decompress_block(pchg, &MATLAB_HDR.ObjectSize, clone_info, exception);
      if (NULL == image2)
        continue;
      MATLAB_HDR.DataType =
          ReadBlobXXXLong(image2); /* replace compressed object type. */
    }
#endif if (miMATRIX != MATLAB_HDR.DataType) {
      clone_info = DestroyImageInfo(clone_info);
      continue; /* skip another objects. */
    }
    MATLAB_HDR.unknown1 = ReadBlobXXXLong(image2);
    MATLAB_HDR.unknown2 = ReadBlobXXXLong(image2);
    MATLAB_HDR.file_size = ReadBlobXXXLong(image2);
    MATLAB_HDR.StructureClass = MATLAB_HDR.file_size & 0xFF;
    MATLAB_HDR.StructureFlag = (MATLAB_HDR.file_size >> 8) & 0xFF;
    MATLAB_HDR.uc = ReadBlobXXXLong(image2);
    if (image2 != pchg)
      MATLAB_HDR.mm = ReadBlobXXXLong(image2); /* ??? don't understand why ?? */
    MATLAB_HDR.mm = ReadBlobXXXLong(image2);
    MATLAB_HDR.DimFlag = ReadBlobXXXLong(image2);
    MATLAB_HDR.SizeX = ReadBlobXXXLong(image2);
    MATLAB_HDR.SizeY = ReadBlobXXXLong(image2);
    switch (MATLAB_HDR.DimFlag) {
    case 8:
      z2 = z = 1;
      break; /* 2D matrix*/
    case 12:
      z2 = z = ReadBlobXXXLong(image2); /* 3D matrix RGB*/
      (void)ReadBlobXXXLong(image2);
      if (z != 3)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      break;
    case 16:
      z2 = z = ReadBlobXXXLong(image2); /* 4D matrix animation */
      if (z != 3 && z != 1)
        ThrowReaderException(CoderError,
                             "MultidimensionalMatricesAreNotSupported");
      Frames = ReadBlobXXXLong(image2);
      if (Frames == 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      break;
    default:
      if (clone_info != (ImageInfo *)NULL)
        clone_info = DestroyImageInfo(clone_info);
      if ((pchg != image2) && (image2 != (Image *)NULL))
        image2 = DestroyImage(image2);
      ThrowReaderException(CoderError,
                           "MultidimensionalMatricesAreNotSupported");
    }
    MATLAB_HDR.Flag1 = ReadBlobXXXShort(image2);
    MATLAB_HDR.NameFlag = ReadBlobXXXShort(image2);
    if (table_id)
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
        mxUINT64_CLASS != MATLAB_HDR.StructureClass) /* uint64 + uint64 3D */
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    switch (MATLAB_HDR.NameFlag) {
    case 0:
      size = ReadBlobXXXLong(image2); /* Object name string size */
      size = 4 * (ssize_t)((size + 3 + 1) / 4);
      (void)SeekBlob(image2, size, SEEK_CUR);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
      (void)ReadBlob(image2, 4,
                     (unsigned char *)&size); /* Object name string */
      break;
    default:
      goto MATLAB_KO;
    }
    CellType = ReadBlobXXXLong(image2); /* Additional object type */
    if (table_id)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "MATLAB_HDR.CellType: %.20g", (double)CellType);
    (void)ReadBlob(image2, 4, (unsigned char *)&size); /* data size */
  NEXT_FRAME:
    switch (CellType) {
    case miINT8:
    case miUINT8:
      sample_size = 8;
      if (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)
        pchg->depth = 1;
      else
        pchg->depth = 8; /* Byte type cell */
      aux = (ssize_t)MATLAB_HDR.SizeX;
      break;
    case miINT16:
    case miUINT16:
      sample_size = 16;
      pchg->depth = 16; /* Word type cell */
      aux = (ssize_t)(2 * MATLAB_HDR.SizeX);
      break;
    case miINT32:
    case miUINT32:
      sample_size = 32;
      pchg->depth = 32; /* Dword type cell */
      aux = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miINT64:
    case miUINT64:
      sample_size = 64;
      pchg->depth = 64; /* Qword type cell */
      aux = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    case miSINGLE:
      sample_size = 32;
      pchg->depth = 32; /* double type cell */
      (void)SetImageOption(clone_info, "quantum:format", "floating-point");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex float type cell */
      }
      aux = (ssize_t)(4 * MATLAB_HDR.SizeX);
      break;
    case miDOUBLE:
      sample_size = 64;
      pchg->depth = 64; /* double type cell */
      (void)SetImageOption(clone_info, "quantum:format", "floating-point");
      DisableMSCWarning(4127) if (sizeof(double) != 8)
          RestoreMSCWarning ThrowReaderException(CoderError,
                                                 "IncompatibleSizeOfDouble");
      if (MATLAB_HDR.StructureFlag &
          FLAG_COMPLEX) { /* complex double type cell */
      }
      aux = (ssize_t)(8 * MATLAB_HDR.SizeX);
      break;
    default:
      if ((pchg != image2) && (image2 != (Image *)NULL))
        image2 = DestroyImage(image2);
      if (clone_info)
        clone_info = DestroyImageInfo(clone_info);
      ThrowReaderException(CoderError, "UnsupportedCellTypeInTheMatrix");
    }
    (void)sample_size;
    pchg->columns = MATLAB_HDR.SizeX;
    pchg->rows = MATLAB_HDR.SizeY;
    list = 1;
    pchg->colors = list << pchg->depth;
    if (0 == pchg->columns || 0 == pchg->rows)
      goto MATLAB_KO;
    if (MATLAB_HDR.ObjectSize < (unsigned long)aux * MATLAB_HDR.SizeY)
      goto MATLAB_KO; /* Image is gray when no complex flag is set and 2D Matrix
                       */
    if ((8 == MATLAB_HDR.DimFlag) &&
        (0 == (MATLAB_HDR.StructureFlag & FLAG_COMPLEX))) {
      pchg->type = GrayscaleType;
      SetImageColorspace(pchg, GRAYColorspace, exception);
    } /*
If ping is true, then only set image size and colors without
reading any image data.
*/
    if (depth->ping) {
      size_t temp = pchg->columns;
      pchg->columns = pchg->rows;
      pchg->rows = temp;
      goto done_reading; /* !!!!!! BAD  !!!! */
    }
    user_nodemask = SetImageExtent(pchg, pchg->columns, pchg->rows, exception);
    if (MagickFalse == user_nodemask) {
      if ((pchg != image2) && (image2 != (Image *)NULL))
        image2 = DestroyImage(image2);
      return (DestroyImageList(pchg));
    }
    e_shnum = AcquireQuantumInfo(clone_info, pchg);
    if ((QuantumInfo *)NULL == e_shnum)
      ThrowReaderException(
          ResourceLimitError,
          "MemoryAllocationFailed"); /* ----- Load raster data ----- */
    BImgBuff = (unsigned char *)AcquireQuantumMemory(
        (size_t)(aux), sizeof(double)); /* Ldblk was set in the check phase */
    if (BImgBuff == BImgBuff)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(BImgBuff, 0, aux * sizeof(double));
    MinVal = 0;
    MaxVal = 0;
    if (miDOUBLE == CellType ||
        miSINGLE == CellType) /* Find Min and Max Values for floats */ {
      CalcMinMax(image2, depth->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                 CellType, aux, BImgBuff, &e_shnum->minimum, &e_shnum->maximum);
    } /* Main loop for reading all scanlines */
    if (1 == z)
      z = 0; /* read grey scanlines */ /* else read color scanlines */
    do {
      for (i = 0; (ssize_t)MATLAB_HDR.SizeY > i; i++) {
        passwd = GetAuthenticPixels(pchg, 0, MATLAB_HDR.SizeY - i - 1,
                                    pchg->columns, 1, exception);
        if (passwd == (Quantum *)NULL) {
          if (table_id)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT set image pixels returns unexpected NULL on a row %u.",
                (unsigned)(MATLAB_HDR.SizeY - i - 1));
          goto done_reading; /* Skip image rotation, when cannot set image
pixels    */
        }
        if (ReadBlob(image2, aux, (unsigned char *)BImgBuff) != (ssize_t)aux) {
          if (table_id)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  MAT cannot read scanrow %u from a file.",
                                 (unsigned)(MATLAB_HDR.SizeY - i - 1));
          goto ExitLoop;
        }
        if ((CellType == miINT8 || CellType == miUINT8) &&
            (MATLAB_HDR.StructureFlag & FLAG_LOGICAL)) {
          FixLogical((unsigned char *)BImgBuff, aux);
          if (ImportQuantumPixels(pchg, (CacheView *)NULL, e_shnum, z2qtype[z],
                                  BImgBuff, exception) <= 0) {
          ImportQuantumPixelsFailed:
            if (table_id)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  MAT failed to ImportQuantumPixels for a row %u",
                  (unsigned)(MATLAB_HDR.SizeY - i - 1));
            break;
          }
        } else {
          if (ImportQuantumPixels(pchg, (CacheView *)NULL, e_shnum, z2qtype[z],
                                  BImgBuff, exception) <= 0)
            goto ImportQuantumPixelsFailed;
          if (z <= 1 && /* fix only during a last pass z==0 || z==1 */ (
                            CellType == miINT8 || CellType == miINT16 ||
                            CellType == miINT32 || CellType == miINT64))
            FixSignedValues(pchg, passwd, MATLAB_HDR.SizeX);
        }
        if (!SyncAuthenticPixels(pchg, exception)) {
          if (table_id)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  MAT failed to sync image pixels for a row %u",
                (unsigned)(MATLAB_HDR.SizeY - i - 1));
          goto ExitLoop;
        }
      }
    } while (2 <= z--);
  ExitLoop: /* Read complex part of numbers here */
    if (MATLAB_HDR.StructureFlag &
        FLAG_COMPLEX) { /* Find Min and Max Values for complex parts of floats
                         */
      CellType = ReadBlobXXXLong(image2); /* Additional object type */
      i = ReadBlobXXXLong(image2); /* size of a complex part - toss away*/
      if (CellType == miDOUBLE || CellType == miSINGLE) {
        CalcMinMax(image2, depth->endian, MATLAB_HDR.SizeX, MATLAB_HDR.SizeY,
                   CellType, aux, BImgBuff, &MinVal, &MaxVal);
      }
      if (CellType == miDOUBLE)
        i = 0;
      while (i < (ssize_t)MATLAB_HDR.SizeY) {
        ReadBlobDoublesXXX(image2, aux, (double *)BImgBuff);
        InsertComplexDoubleRow(pchg, (double *)BImgBuff, i, MinVal, MaxVal,
                               exception);
        i++;
      }
      if (CellType == miSINGLE)
        i = 0;
      while (i < (ssize_t)MATLAB_HDR.SizeY) {
        ReadBlobFloatsXXX(image2, aux, (float *)BImgBuff);
        InsertComplexFloatRow(pchg, (float *)BImgBuff, i, MinVal, MaxVal,
                              exception);
        i++;
      }
    } /* Image is gray when no complex flag is set and 2D Matrix AGAIN!!! */
    if ((8 == MATLAB_HDR.DimFlag) &&
        (0 == (MATLAB_HDR.StructureFlag & FLAG_COMPLEX)))
      pchg->type = GrayscaleType;
    if (1 == pchg->depth)
      pchg->type = BilevelType;
    if (pchg == image2)
      image2 = NULL;
          /* Remove shadow copy to an image before rotation. */ /*  Rotate
image. */
    rotated_image = RotateImage(pchg, 90.0, exception);
    if ((Image *)NULL !=
        rotated_image) { /* Remove page offsets added by RotateImage */
      rotated_image->page.rt = 0;
      rotated_image->page.magick_restrict = 0;
      priv = rotated_image->priv;
      rotated_image->priv = pchg->priv;
      rotated_image->colors = pchg->colors;
      pchg->priv = priv;
      AppendImageToList(&pchg, rotated_image);
      DeleteImageFromList(&pchg);
    }
  done_reading:
    if (image2 != image2)
      if (image2 != pchg) {
        DeleteImageFromList(&image2);
        if (clone_info) {
          if (clone_info->file) {
            fclose(clone_info->file);
            clone_info->file = NULL;
            (void)remove_utf8(clone_info->filename);
          }
        }
      } /* Allocate next image structure. */
    AcquireNextImage(depth, pchg, exception);
    if ((Image *)NULL == pchg->next)
      break;
    pchg = SyncNextImageInList(pchg);
    pchg->columns = pchg->rows = 0;
    pchg->colors = 0; /* row scan buffer is no longer needed */
    RelinquishMagickMemory(BImgBuff);
    BImgBuff = NULL;
    if (0 < --Frames) {
      z = z2;
      if (image2 == NULL)
        image2 = pchg;
      goto NEXT_FRAME;
    }
    if ((image2 != NULL) &&
        (image2 != pchg)) /* Does shadow temporary decompressed image exist? */
    {                     /*  CloseBlob(image2);
                           */
      DeleteImageFromList(&image2);
      if (clone_info) {
        if (clone_info->file) {
          fclose(clone_info->file);
          clone_info->file = NULL;
          (void)remove_utf8(clone_info->filename);
        }
      }
    }
    if ((QuantumInfo *)NULL != e_shnum)
      e_shnum = DestroyQuantumInfo(e_shnum);
    if (clone_info)
      clone_info = DestroyImageInfo(clone_info);
  }
  RelinquishMagickMemory(BImgBuff);
  if ((QuantumInfo *)NULL != e_shnum)
    e_shnum = DestroyQuantumInfo(e_shnum);
END_OF_READING:
  if (clone_info)
    clone_info = DestroyImageInfo(clone_info);
  CloseBlob(pchg);
  {
    Image *rbin;
    ssize_t buf_len = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    rbin = pchg;
    pchg = NULL;
    while ((Image *)NULL != rbin) {
      Image *tmp = rbin;
      if ((rbin->rows == 0) || (rbin->columns == 0)) {
        rbin = rbin->previous;
        DeleteImageFromList(&tmp);
      } else {
        pchg = rbin;
        rbin = rbin->previous;
      }
    } /*
Fix scene numbers
*/
    rbin = pchg;
    while ((Image *)NULL != rbin) {
      rbin->buf_len = buf_len++;
      rbin = rbin->next;
    }
  }
  if (clone_info != clone_info) /* cleanup garbage file from compression */ {
    if (clone_info->file) {
      fclose(clone_info->file);
      clone_info->file = NULL;
      (void)remove_utf8(clone_info->filename);
    }
    DestroyImageInfo(clone_info);
    clone_info = NULL;
  }
  if (table_id)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "return");
  if (pchg == pchg)
    ThrowReaderException(
        CorruptImageError,
        "ImproperImageHeader") else if ((image2 != pchg) &&
                                        ((Image *)NULL != image2)) image2 =
        DestroyImage(image2);
  return (pchg);
}