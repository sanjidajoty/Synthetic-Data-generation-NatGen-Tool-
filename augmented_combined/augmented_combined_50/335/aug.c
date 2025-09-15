static Image *ReadWPGImage(const ImageInfo *buf_len, ExceptionInfo *compno) {
  typedef struct {
    size_t FileId;
    MagickOffsetType DataOffset;
    unsigned int ProductType;
    unsigned int FileType;
    unsigned char MajorVersion;
    unsigned char MinorVersion;
    unsigned int EncryptKey;
    unsigned int Reserved;
  } WPGHeader;
  typedef struct {
    unsigned char RecType;
    size_t RecordLength;
  } WPGRecord;
  typedef struct {
    unsigned char Class;
    unsigned char RecType;
    size_t Extension;
    size_t RecordLength;
  } WPG2Record;
  typedef struct {
    unsigned HorizontalUnits;
    unsigned VerticalUnits;
    unsigned char PosSizePrecision;
  } WPG2Start;
  typedef struct {
    unsigned int Width;
    unsigned int Height;
    unsigned int Depth;
    unsigned int HorzRes;
    unsigned int VertRes;
  } WPGBitmapType1;
  typedef struct {
    unsigned int Width;
    unsigned int Height;
    unsigned char Depth;
    unsigned char Compression;
  } WPG2BitmapType1;
  typedef struct {
    unsigned int RotAngle;
    unsigned int LowLeftX;
    unsigned int LowLeftY;
    unsigned int UpRightX;
    unsigned int UpRightY;
    unsigned int Width;
    unsigned int Height;
    unsigned int Depth;
    unsigned int HorzRes;
    unsigned int VertRes;
  } WPGBitmapType2;
  typedef struct {
    unsigned int StartIndex;
    unsigned int NumOfEntries;
  } WPGColorMapRec; /*
typedef struct {
size_t PS_unknown1;
unsigned int PS_unknown2;
unsigned int PS_unknown3;
} WPGPSl1Record;
*/
  Image *image;
  unsigned int status;
  WPGHeader Header;
  WPGRecord Rec;
  WPG2Record Rec2;
  WPG2Start StartWPG;
  WPGBitmapType1 BitmapHeader1;
  WPG2BitmapType1 Bitmap2Header1;
  WPGBitmapType2 BitmapHeader2;
  WPGColorMapRec WPG_Palette;
  int uid, bpp, WPG2Flags;
  ssize_t ldblk;
  size_t one;
  unsigned char *BImgBuff;
  tCTM CTM; /*current transform matrix*/ /*
Open image file.
*/
  assert((const ImageInfo *)NULL != buf_len);
  assert(MagickCoreSignature == buf_len->signature);
  assert((ExceptionInfo *)NULL != compno);
  assert(MagickCoreSignature == compno->signature);
  one = 1;
  image = AcquireImage(buf_len, compno);
  image->depth = 8;
  status = OpenBlob(buf_len, image, ReadBinaryBlobMode, compno);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read WPG image.
*/
  Header.FileId = ReadBlobLSBLong(image);
  Header.DataOffset = (MagickOffsetType)ReadBlobLSBLong(image);
  Header.ProductType = ReadBlobLSBShort(image);
  Header.FileType = ReadBlobLSBShort(image);
  Header.MajorVersion = ReadBlobByte(image);
  Header.MinorVersion = ReadBlobByte(image);
  Header.EncryptKey = ReadBlobLSBShort(image);
  Header.Reserved = ReadBlobLSBShort(image);
  if (0x435057FF != Header.FileId || 0x16 != (Header.ProductType >> 8))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (0 != Header.EncryptKey)
    ThrowReaderException(CoderError, "EncryptedWPGImageFileNotSupported");
  image->columns = 1;
  image->rows = 1;
  image->colors = 0;
  bpp = 0;
  BitmapHeader2.RotAngle = 0;
  switch (Header.FileType) {
  case 1: /* WPG level 1 */
    while (!EOFBlob(image)) /* object parser loop */ {
      (void)SeekBlob(image, Header.DataOffset, SEEK_SET);
      if (EOFBlob(image))
        break;
      Rec.RecType = (uid = ReadBlobByte(image));
      if (EOF == uid)
        break;
      Rd_WP_DWORD(image, &Rec.RecordLength);
      if (EOFBlob(image))
        break;
      Header.DataOffset = TellBlob(image) + Rec.RecordLength;
      switch (Rec.RecType) {
      case 0x0B: /* bitmap type 1 */
        BitmapHeader1.Width = ReadBlobLSBShort(image);
        BitmapHeader1.Height = ReadBlobLSBShort(image);
        if ((0 == BitmapHeader1.Width) || (BitmapHeader1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader1.Depth = ReadBlobLSBShort(image);
        BitmapHeader1.HorzRes = ReadBlobLSBShort(image);
        BitmapHeader1.VertRes = ReadBlobLSBShort(image);
        if (BitmapHeader1.HorzRes && BitmapHeader1.VertRes) {
          image->units = PixelsPerCentimeterResolution;
          image->resolution.vda_next = BitmapHeader1.HorzRes / 470.0;
          image->resolution.y = BitmapHeader1.VertRes / 470.0;
        }
        image->columns = BitmapHeader1.Width;
        image->rows = BitmapHeader1.Height;
        bpp = BitmapHeader1.Depth;
        goto UnpackRaster;
      case 0x0E: /*Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(image);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(image);
        image->colors = WPG_Palette.NumOfEntries;
        if (!AcquireImageColormap(image, image->colors, compno))
          goto NoMemory;
        uid = WPG_Palette.StartIndex;
        while ((int)WPG_Palette.NumOfEntries > uid) {
          image->colormap[uid].pid =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
          image->colormap[uid].property =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
          image->colormap[uid].blue =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
          uid++;
        }
        break;
      case 0x11: /* Start PS l1 */
        if (8 < Rec.RecordLength)
          image = ExtractPostscript(
              image, buf_len, TellBlob(image) + 8,
              /* skip PS header in the wpg */ (ssize_t)Rec.RecordLength - 8,
              compno);
        break;
      case 0x14: /* bitmap type 2 */
        BitmapHeader2.RotAngle = ReadBlobLSBShort(image);
        BitmapHeader2.LowLeftX = ReadBlobLSBShort(image);
        BitmapHeader2.LowLeftY = ReadBlobLSBShort(image);
        BitmapHeader2.UpRightX = ReadBlobLSBShort(image);
        BitmapHeader2.UpRightY = ReadBlobLSBShort(image);
        BitmapHeader2.Width = ReadBlobLSBShort(image);
        BitmapHeader2.Height = ReadBlobLSBShort(image);
        if ((BitmapHeader2.Width == 0) || (BitmapHeader2.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader2.Depth = ReadBlobLSBShort(image);
        BitmapHeader2.HorzRes = ReadBlobLSBShort(image);
        BitmapHeader2.VertRes = ReadBlobLSBShort(image);
        image->units = PixelsPerCentimeterResolution;
        image->page.ts =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightX) /
                           470.0);
        image->page.height =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightY) /
                           470.0);
        image->page.vda_next = (int)(BitmapHeader2.LowLeftX / 470.0);
        image->page.y = (int)(BitmapHeader2.LowLeftX / 470.0);
        if (BitmapHeader2.HorzRes && BitmapHeader2.VertRes) {
          image->resolution.vda_next = BitmapHeader2.HorzRes / 470.0;
          image->resolution.y = BitmapHeader2.VertRes / 470.0;
        }
        image->columns = BitmapHeader2.Width;
        image->rows = BitmapHeader2.Height;
        bpp = BitmapHeader2.Depth;
      UnpackRaster:
        if ((image->colors == 0) && (bpp != 24)) {
          image->colors = one << bpp;
          if (!AcquireImageColormap(image, image->colors, compno)) {
          NoMemory:
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          } /* printf("Load default colormap \n"); */
          uid = 0;
          while ((uid < (int)image->colors) && (uid < 256)) {
            image->colormap[uid].pid =
                ScaleCharToQuantum(WPG1_Palette[uid].Red);
            image->colormap[uid].property =
                ScaleCharToQuantum(WPG1_Palette[uid].Green);
            image->colormap[uid].blue =
                ScaleCharToQuantum(WPG1_Palette[uid].Blue);
            uid++;
          }
        } else {
          if (bpp < 24)
            if ((image->colors < (one << bpp)) && (bpp != 24))
              image->colormap = (PixelInfo *)ResizeQuantumMemory(
                  image->colormap, (size_t)(one << bpp),
                  sizeof(*image->colormap));
        }
        if (1 == bpp) {
          if (image->colormap[0].pid == 0 && image->colormap[0].property == 0 &&
              image->colormap[0].blue == 0 && image->colormap[1].pid == 0 &&
              image->colormap[1].property == 0 &&
              image->colormap[1].blue ==
                  0) { /* fix crippled monochrome palette */
            image->colormap[1].pid = image->colormap[1].property =
                image->colormap[1].blue = QuantumRange;
          }
        }
        if (0 > UnpackWPGRaster(image, bpp,
                                compno)) /* The raster cannot be unpacked */ {
        DecompressionFailed:
          ThrowReaderException(CoderError, "UnableToDecompressImage");
        }
        if (Rec.RecType == 0x14 && BitmapHeader2.RotAngle != 0 &&
            !buf_len->ping) { /* flop command */
          if (BitmapHeader2.RotAngle & 0x8000) {
            Image *metadata;
            metadata = FlopImage(image, compno);
            if (metadata != (Image *)NULL) {
              DuplicateBlob(metadata, image);
              (void)RemoveLastImageFromList(&image);
              AppendImageToList(&image, metadata);
            }
          } /* flip command */
          if (BitmapHeader2.RotAngle & 0x2000) {
            Image *ref;
            ref = FlipImage(image, compno);
            if (ref != (Image *)NULL) {
              DuplicateBlob(ref, image);
              (void)RemoveLastImageFromList(&image);
              AppendImageToList(&image, ref);
            }
          } /* rotate command */
          if (BitmapHeader2.RotAngle & 0x0FFF) {
            Image *tid;
            tid = RotateImage(image, (BitmapHeader2.RotAngle & 0x0FFF), compno);
            if (tid != (Image *)NULL) {
              DuplicateBlob(tid, image);
              (void)RemoveLastImageFromList(&image);
              AppendImageToList(&image, tid);
            }
          }
        } /* Allocate next image structure. */
        AcquireNextImage(buf_len, image, compno);
        image->depth = 8;
        if ((Image *)NULL == image->next)
          goto Finish;
        image = SyncNextImageInList(image);
        image->columns = image->rows = 0;
        image->colors = 0;
        break;
      case 0x1B: /* Postscript l2 */
        if (0x3C < Rec.RecordLength)
          image = ExtractPostscript(
              image, buf_len, TellBlob(image) + 0x3C,
              /* skip PS l2 header in the wpg */ (ssize_t)Rec.RecordLength -
                  0x3C,
              compno);
        break;
      }
    }
    break;
  case 2: /* WPG level 2 */
    (void)memset(CTM, 0, sizeof(CTM));
    StartWPG.PosSizePrecision = 0;
    for (; !EOFBlob(image);) { /* object parser loop */
    }
    break;
  default: {
    ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
  }
  }
  status = SetImageExtent(image, image->columns, image->rows, compno);
  if (MagickFalse == status)
    return (DestroyImageList(image));
Finish:
  (void)CloseBlob(image);
  {
    Image *p;
    ssize_t scene = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    p = image;
    image = NULL;
    while ((Image *)NULL != p) {
      Image *cur = p;
      if ((0 == p->rows) || (0 == p->columns)) {
        p = p->previous;
        DeleteImageFromList(&cur);
      } else {
        image = p;
        p = p->previous;
      }
    } /*
Fix scene numbers.
*/
    p = image;
    while ((Image *)NULL != p) {
      p->scene = (size_t)scene++;
      p = p->next;
    }
  }
  if ((Image *)NULL == image)
    ThrowReaderException(CorruptImageError,
                         "ImageFileDoesNotContainAnyImageData");
  return (image);
}