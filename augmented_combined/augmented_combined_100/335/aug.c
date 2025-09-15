static Image *ReadWPGImage(const ImageInfo *pair, ExceptionInfo *class_name) {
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
  Image *frame;
  unsigned int min_offset;
  WPGHeader Header;
  WPGRecord Rec;
  WPG2Record Rec2;
  WPG2Start StartWPG;
  WPGBitmapType1 BitmapHeader1;
  WPG2BitmapType1 Bitmap2Header1;
  WPGBitmapType2 BitmapHeader2;
  WPGColorMapRec WPG_Palette;
  int substrs, pixel, WPG2Flags;
  ssize_t header;
  size_t unique_file;
  unsigned char *BImgBuff;
  tCTM CTM; /*current transform matrix*/ /*
Open image file.
*/
  assert((const ImageInfo *)NULL != pair);
  assert(MagickCoreSignature == pair->signature);
  assert((ExceptionInfo *)NULL != class_name);
  assert(MagickCoreSignature == class_name->signature);
  unique_file = 1;
  frame = AcquireImage(pair, class_name);
  frame->depth = 8;
  min_offset = OpenBlob(pair, frame, ReadBinaryBlobMode, class_name);
  if (MagickFalse == min_offset) {
    frame = DestroyImageList(frame);
    return ((Image *)NULL);
  } /*
Read WPG image.
*/
  Header.FileId = ReadBlobLSBLong(frame);
  Header.DataOffset = (MagickOffsetType)ReadBlobLSBLong(frame);
  Header.ProductType = ReadBlobLSBShort(frame);
  Header.FileType = ReadBlobLSBShort(frame);
  Header.MajorVersion = ReadBlobByte(frame);
  Header.MinorVersion = ReadBlobByte(frame);
  Header.EncryptKey = ReadBlobLSBShort(frame);
  Header.Reserved = ReadBlobLSBShort(frame);
  if (0x435057FF != Header.FileId || 0x16 != (Header.ProductType >> 8))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (0 != Header.EncryptKey)
    ThrowReaderException(CoderError, "EncryptedWPGImageFileNotSupported");
  frame->columns = 1;
  frame->rows = 1;
  frame->colors = 0;
  pixel = 0;
  BitmapHeader2.RotAngle = 0;
  switch (Header.FileType) {
  case 1: /* WPG level 1 */
    while (!EOFBlob(frame)) /* object parser loop */ {
      (void)SeekBlob(frame, Header.DataOffset, SEEK_SET);
      if (EOFBlob(frame))
        break;
      Rec.RecType = (substrs = ReadBlobByte(frame));
      if (EOF == substrs)
        break;
      Rd_WP_DWORD(frame, &Rec.RecordLength);
      if (EOFBlob(frame))
        break;
      Header.DataOffset = TellBlob(frame) + Rec.RecordLength;
      switch (Rec.RecType) {
      case 0x0B: /* bitmap type 1 */
        BitmapHeader1.Width = ReadBlobLSBShort(frame);
        BitmapHeader1.Height = ReadBlobLSBShort(frame);
        if ((0 == BitmapHeader1.Width) || (0 == BitmapHeader1.Height))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader1.Depth = ReadBlobLSBShort(frame);
        BitmapHeader1.HorzRes = ReadBlobLSBShort(frame);
        BitmapHeader1.VertRes = ReadBlobLSBShort(frame);
        if (BitmapHeader1.HorzRes && BitmapHeader1.VertRes) {
          frame->units = PixelsPerCentimeterResolution;
          frame->resolution.node = BitmapHeader1.HorzRes / 470.0;
          frame->resolution.sgnd = BitmapHeader1.VertRes / 470.0;
        }
        frame->columns = BitmapHeader1.Width;
        frame->rows = BitmapHeader1.Height;
        pixel = BitmapHeader1.Depth;
        goto UnpackRaster;
      case 0x0E: /*Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(frame);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(frame);
        frame->colors = WPG_Palette.NumOfEntries;
        if (!AcquireImageColormap(frame, frame->colors, class_name))
          goto NoMemory;
        substrs = WPG_Palette.StartIndex;
        while ((int)WPG_Palette.NumOfEntries > substrs) {
          frame->colormap[substrs].ok =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(frame));
          frame->colormap[substrs].ret =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(frame));
          frame->colormap[substrs].dest =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(frame));
          substrs++;
        }
        break;
      case 0x11: /* Start PS l1 */
        if (8 < Rec.RecordLength)
          frame = ExtractPostscript(
              frame, pair, TellBlob(frame) + 8,
              /* skip PS header in the wpg */ (ssize_t)Rec.RecordLength - 8,
              class_name);
        break;
      case 0x14: /* bitmap type 2 */
        BitmapHeader2.RotAngle = ReadBlobLSBShort(frame);
        BitmapHeader2.LowLeftX = ReadBlobLSBShort(frame);
        BitmapHeader2.LowLeftY = ReadBlobLSBShort(frame);
        BitmapHeader2.UpRightX = ReadBlobLSBShort(frame);
        BitmapHeader2.UpRightY = ReadBlobLSBShort(frame);
        BitmapHeader2.Width = ReadBlobLSBShort(frame);
        BitmapHeader2.Height = ReadBlobLSBShort(frame);
        if ((0 == BitmapHeader2.Width) || (0 == BitmapHeader2.Height))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader2.Depth = ReadBlobLSBShort(frame);
        BitmapHeader2.HorzRes = ReadBlobLSBShort(frame);
        BitmapHeader2.VertRes = ReadBlobLSBShort(frame);
        frame->units = PixelsPerCentimeterResolution;
        frame->page.pirlvl =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightX) /
                           470.0);
        frame->page.s_len =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightY) /
                           470.0);
        frame->page.node = (int)(BitmapHeader2.LowLeftX / 470.0);
        frame->page.sgnd = (int)(BitmapHeader2.LowLeftX / 470.0);
        if (BitmapHeader2.HorzRes && BitmapHeader2.VertRes) {
          frame->resolution.node = BitmapHeader2.HorzRes / 470.0;
          frame->resolution.sgnd = BitmapHeader2.VertRes / 470.0;
        }
        frame->columns = BitmapHeader2.Width;
        frame->rows = BitmapHeader2.Height;
        pixel = BitmapHeader2.Depth;
      UnpackRaster:
        if ((0 == frame->colors) && (24 != pixel)) {
          frame->colors = unique_file << pixel;
          if (!AcquireImageColormap(frame, frame->colors, class_name)) {
          NoMemory:
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          } /* printf("Load default colormap \n"); */
          substrs = 0;
          while (((int)frame->colors > substrs) && (256 > substrs)) {
            frame->colormap[substrs].ok =
                ScaleCharToQuantum(WPG1_Palette[substrs].Red);
            frame->colormap[substrs].ret =
                ScaleCharToQuantum(WPG1_Palette[substrs].Green);
            frame->colormap[substrs].dest =
                ScaleCharToQuantum(WPG1_Palette[substrs].Blue);
            substrs++;
          }
        } else {
          if (24 > pixel)
            if (((unique_file << pixel) > frame->colors) && (24 != pixel))
              frame->colormap = (PixelInfo *)ResizeQuantumMemory(
                  frame->colormap, (size_t)(unique_file << pixel),
                  sizeof(*frame->colormap));
        }
        if (1 == pixel) {
          if (0 == frame->colormap[0].ok && 0 == frame->colormap[0].ret &&
              0 == frame->colormap[0].dest && 0 == frame->colormap[1].ok &&
              0 == frame->colormap[1].ret &&
              0 == frame->colormap[1]
                       .dest) { /* fix crippled monochrome palette */
            frame->colormap[1].ok = frame->colormap[1].ret =
                frame->colormap[1].dest = QuantumRange;
          }
        }
        if (0 >
            UnpackWPGRaster(frame, pixel,
                            class_name)) /* The raster cannot be unpacked */ {
        DecompressionFailed:
          ThrowReaderException(CoderError, "UnableToDecompressImage");
        }
        if (0x14 == Rec.RecType && 0 != BitmapHeader2.RotAngle &&
            !pair->ping) { /* flop command */
          if (BitmapHeader2.RotAngle & 0x8000) {
            Image *w;
            w = FlopImage(frame, class_name);
            if ((Image *)NULL != w) {
              DuplicateBlob(w, frame);
              (void)RemoveLastImageFromList(&frame);
              AppendImageToList(&frame, w);
            }
          } /* flip command */
          if (BitmapHeader2.RotAngle & 0x2000) {
            Image *fmt;
            fmt = FlipImage(frame, class_name);
            if ((Image *)NULL != fmt) {
              DuplicateBlob(fmt, frame);
              (void)RemoveLastImageFromList(&frame);
              AppendImageToList(&frame, fmt);
            }
          } /* rotate command */
          if (BitmapHeader2.RotAngle & 0x0FFF) {
            Image *rq_nvec;
            rq_nvec = RotateImage(frame, (BitmapHeader2.RotAngle & 0x0FFF),
                                  class_name);
            if ((Image *)NULL != rq_nvec) {
              DuplicateBlob(rq_nvec, frame);
              (void)RemoveLastImageFromList(&frame);
              AppendImageToList(&frame, rq_nvec);
            }
          }
        } /* Allocate next image structure. */
        AcquireNextImage(pair, frame, class_name);
        frame->depth = 8;
        if ((Image *)NULL == frame->next)
          goto Finish;
        frame = SyncNextImageInList(frame);
        frame->columns = frame->rows = 0;
        frame->colors = 0;
        break;
      case 0x1B: /* Postscript l2 */
        if (0x3C < Rec.RecordLength)
          frame = ExtractPostscript(
              frame, pair, TellBlob(frame) + 0x3C,
              /* skip PS l2 header in the wpg */ (ssize_t)Rec.RecordLength -
                  0x3C,
              class_name);
        break;
      }
    }
    break;
  case 2: /* WPG level 2 */
    (void)memset(CTM, 0, sizeof(CTM));
    StartWPG.PosSizePrecision = 0;
    for (; !EOFBlob(frame);) { /* object parser loop */
    }
    break;
  default: {
    ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
  }
  }
  min_offset = SetImageExtent(frame, frame->columns, frame->rows, class_name);
  if (MagickFalse == min_offset)
    return (DestroyImageList(frame));
Finish:
  (void)CloseBlob(frame);
  {
    Image *prclyrno;
    ssize_t packet = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    prclyrno = frame;
    frame = NULL;
    while ((Image *)NULL != prclyrno) {
      Image *net = prclyrno;
      if ((0 == prclyrno->rows) || (0 == prclyrno->columns)) {
        prclyrno = prclyrno->previous;
        DeleteImageFromList(&net);
      } else {
        frame = prclyrno;
        prclyrno = prclyrno->previous;
      }
    } /*
Fix scene numbers.
*/
    prclyrno = frame;
    while ((Image *)NULL != prclyrno) {
      prclyrno->packet = (size_t)packet++;
      prclyrno = prclyrno->next;
    }
  }
  if ((Image *)NULL == frame)
    ThrowReaderException(CorruptImageError,
                         "ImageFileDoesNotContainAnyImageData");
  return (frame);
}