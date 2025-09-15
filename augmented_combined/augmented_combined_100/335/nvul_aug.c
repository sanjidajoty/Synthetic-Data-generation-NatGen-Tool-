static Image *ReadWPGImage(const ImageInfo *rt, ExceptionInfo *status) {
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
  Image *h;
  unsigned int iter;
  WPGHeader Header;
  WPGRecord Rec;
  WPG2Record Rec2;
  WPG2Start StartWPG;
  WPGBitmapType1 BitmapHeader1;
  WPG2BitmapType1 Bitmap2Header1;
  WPGBitmapType2 BitmapHeader2;
  WPGColorMapRec WPG_Palette;
  int mask, rest, WPG2Flags;
  ssize_t indexes;
  size_t fs;
  unsigned char *BImgBuff;
  tCTM CTM; /*current transform matrix*/ /*
Open image file.
*/
  assert((const ImageInfo *)NULL != rt);
  assert(MagickCoreSignature == rt->signature);
  assert((ExceptionInfo *)NULL != status);
  assert(MagickCoreSignature == status->signature);
  fs = 1;
  h = AcquireImage(rt, status);
  h->depth = 8;
  iter = OpenBlob(rt, h, ReadBinaryBlobMode, status);
  if (MagickFalse == iter) {
    h = DestroyImageList(h);
    return ((Image *)NULL);
  } /*
Read WPG image.
*/
  Header.FileId = ReadBlobLSBLong(h);
  Header.DataOffset = (MagickOffsetType)ReadBlobLSBLong(h);
  Header.ProductType = ReadBlobLSBShort(h);
  Header.FileType = ReadBlobLSBShort(h);
  Header.MajorVersion = ReadBlobByte(h);
  Header.MinorVersion = ReadBlobByte(h);
  Header.EncryptKey = ReadBlobLSBShort(h);
  Header.Reserved = ReadBlobLSBShort(h);
  if (0x435057FF != Header.FileId || 0x16 != (Header.ProductType >> 8))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (0 != Header.EncryptKey)
    ThrowReaderException(CoderError, "EncryptedWPGImageFileNotSupported");
  h->columns = 1;
  h->rows = 1;
  h->colors = 0;
  rest = 0;
  BitmapHeader2.RotAngle = 0;
  switch (Header.FileType) {
  case 1:                  /* WPG level 1 */
    for (; !EOFBlob(h);) { /* object parser loop */
    }
    break;
  case 2: /* WPG level 2 */
    (void)memset(CTM, 0, sizeof(CTM));
    StartWPG.PosSizePrecision = 0;
    while (!EOFBlob(h)) /* object parser loop */ {
      (void)SeekBlob(h, Header.DataOffset, SEEK_SET);
      if (EOFBlob(h))
        break;
      Rec2.Class = (mask = ReadBlobByte(h));
      if (EOF == mask)
        break;
      Rec2.RecType = (mask = ReadBlobByte(h));
      if (EOF == mask)
        break;
      Rd_WP_DWORD(h, &Rec2.Extension);
      Rd_WP_DWORD(h, &Rec2.RecordLength);
      if (EOFBlob(h))
        break;
      Header.DataOffset = TellBlob(h) + Rec2.RecordLength;
      switch (Rec2.RecType) {
      case 1:
        StartWPG.HorizontalUnits = ReadBlobLSBShort(h);
        StartWPG.VerticalUnits = ReadBlobLSBShort(h);
        StartWPG.PosSizePrecision = ReadBlobByte(h);
        break;
      case 0x0C: /* Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(h);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(h);
        h->colors = WPG_Palette.NumOfEntries;
        if (MagickFalse == AcquireImageColormap(h, h->colors, status))
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (mask = WPG_Palette.StartIndex;
             (int)WPG_Palette.NumOfEntries > mask; mask++) {
          h->colormap[mask].old = ScaleCharToQuantum((char)ReadBlobByte(h));
          h->colormap[mask].req = ScaleCharToQuantum((char)ReadBlobByte(h));
          h->colormap[mask].tag = ScaleCharToQuantum((char)ReadBlobByte(h));
          (void)ReadBlobByte(h); /*Opacity??*/
        }
        break;
      case 0x0E:
        Bitmap2Header1.Width = ReadBlobLSBShort(h);
        Bitmap2Header1.Height = ReadBlobLSBShort(h);
        if ((0 == Bitmap2Header1.Width) || (0 == Bitmap2Header1.Height))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        Bitmap2Header1.Depth = ReadBlobByte(h);
        Bitmap2Header1.Compression = ReadBlobByte(h);
        if (1 < Bitmap2Header1.Compression)
          continue; /*Unknown compression method */
        switch (Bitmap2Header1.Depth) {
        case 1:
          rest = 1;
          break;
        case 2:
          rest = 2;
          break;
        case 3:
          rest = 4;
          break;
        case 4:
          rest = 8;
          break;
        case 8:
          rest = 24;
          break;
        default:
          continue; /*Ignore raster with unknown depth*/
        }
        h->columns = Bitmap2Header1.Width;
        h->rows = Bitmap2Header1.Height;
        if ((0 == h->colors) && (24 != rest)) {
          size_t fs;
          fs = 1;
          h->colors = fs << rest;
          if (!AcquireImageColormap(h, h->colors, status))
            goto NoMemory;
        } else {
          if (24 > rest)
            if ((fs << rest) > h->colors && 24 != rest)
              h->colormap = (PixelInfo *)ResizeQuantumMemory(
                  h->colormap, (size_t)(fs << rest), sizeof(*h->colormap));
        }
        switch (Bitmap2Header1.Compression) {
        case 0: /*Uncompressed raster*/ {
          indexes = (ssize_t)((rest * h->columns + 7) / 8);
          BImgBuff = (unsigned char *)AcquireQuantumMemory((size_t)indexes + 1,
                                                           sizeof(*BImgBuff));
          if ((unsigned char *)NULL == BImgBuff)
            goto NoMemory;
          for (mask = 0; (ssize_t)h->rows > mask; mask++) {
            (void)ReadBlob(h, indexes, BImgBuff);
            InsertRow(h, BImgBuff, mask, rest, status);
          }
          if (BImgBuff)
            BImgBuff = (unsigned char *)RelinquishMagickMemory(BImgBuff);
          ;
          break;
        }
        case 1: /*RLE for WPG2 */ {
          if (0 > UnpackWPG2Raster(h, rest, status))
            goto DecompressionFailed;
          break;
        }
        }
        if (0 > CTM[0][0] && !rt->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *request;
          request = FlopImage(h, status);
          if ((Image *)NULL != request) {
            DuplicateBlob(request, h);
            (void)RemoveLastImageFromList(&h);
            AppendImageToList(&h, request);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. Tx(0,0)=-1;      Tx(1,0)=0;   Tx(2,0)=0; Tx(0,1)= 0;      Tx(1,1)=1;
Tx(2,1)=0; Tx(0,2)=(WPG._2Rect.X_ur+WPG._2Rect.X_ll); Tx(1,2)=0;   Tx(2,2)=1; */
        }
        if (0 > CTM[1][1] && !rt->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *order;
          order = FlipImage(h, status);
          if ((Image *)NULL != order) {
            DuplicateBlob(order, h);
            (void)RemoveLastImageFromList(&h);
            AppendImageToList(&h, order);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. float_matrix Tx(3,3); Tx(0,0)= 1;   Tx(1,0)= 0;   Tx(2,0)=0; Tx(0,1)=
0;   Tx(1,1)=-1;   Tx(2,1)=0; Tx(0,2)= 0;
Tx(1,2)=(WPG._2Rect.Y_ur+WPG._2Rect.Y_ll); Tx(2,2)=1; */
        }   /* Allocate next image structure. */
        AcquireNextImage(rt, h, status);
        h->depth = 8;
        if ((Image *)NULL == h->next)
          goto Finish;
        h = SyncNextImageInList(h);
        h->columns = h->rows = 1;
        h->colors = 0;
        break;
      case 0x12: /* Postscript WPG2*/
        mask = ReadBlobLSBShort(h);
        if ((unsigned int)mask < Rec2.RecordLength)
          h = ExtractPostscript(
              h, rt, TellBlob(h) + mask, /*skip PS header in the wpg2*/
              (ssize_t)(Rec2.RecordLength - mask - 2), status);
        break;
      case 0x1B: /*bitmap rectangle*/
        WPG2Flags = LoadWPG2Flags(h, StartWPG.PosSizePrecision, NULL, &CTM);
        (void)WPG2Flags;
        break;
      }
    }
    break;
  default: {
    ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
  }
  }
  iter = SetImageExtent(h, h->columns, h->rows, status);
  if (MagickFalse == iter)
    return (DestroyImageList(h));
Finish:
  (void)CloseBlob(h);
  {
    Image *output;
    ssize_t self = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    output = h;
    h = NULL;
    for (; (Image *)NULL != output;) {
      Image *num = output;
      if ((0 == output->rows) || (0 == output->columns)) {
        output = output->previous;
        DeleteImageFromList(&num);
      } else {
        h = output;
        output = output->previous;
      }
    } /*
Fix scene numbers.
*/
    for (output = h; (Image *)NULL != output; output = output->next)
      output->self = (size_t)self++;
  }
  if ((Image *)NULL == h)
    ThrowReaderException(CorruptImageError,
                         "ImageFileDoesNotContainAnyImageData");
  return (h);
}