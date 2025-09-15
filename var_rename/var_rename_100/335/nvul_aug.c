static Image *ReadWPGImage(const ImageInfo *rowbytes, ExceptionInfo *prcvind) {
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
  Image *rpx;
  unsigned int shift;
  WPGHeader Header;
  WPGRecord Rec;
  WPG2Record Rec2;
  WPG2Start StartWPG;
  WPGBitmapType1 BitmapHeader1;
  WPG2BitmapType1 Bitmap2Header1;
  WPGBitmapType2 BitmapHeader2;
  WPGColorMapRec WPG_Palette;
  int server, ok, WPG2Flags;
  ssize_t bus;
  size_t trx0;
  unsigned char *BImgBuff;
  tCTM CTM; /*current transform matrix*/ /*
Open image file.
*/
  assert(rowbytes != (const ImageInfo *)NULL);
  assert(rowbytes->signature == MagickCoreSignature);
  assert(prcvind != (ExceptionInfo *)NULL);
  assert(prcvind->signature == MagickCoreSignature);
  trx0 = 1;
  rpx = AcquireImage(rowbytes, prcvind);
  rpx->depth = 8;
  shift = OpenBlob(rowbytes, rpx, ReadBinaryBlobMode, prcvind);
  if (shift == MagickFalse) {
    rpx = DestroyImageList(rpx);
    return ((Image *)NULL);
  } /*
Read WPG image.
*/
  Header.FileId = ReadBlobLSBLong(rpx);
  Header.DataOffset = (MagickOffsetType)ReadBlobLSBLong(rpx);
  Header.ProductType = ReadBlobLSBShort(rpx);
  Header.FileType = ReadBlobLSBShort(rpx);
  Header.MajorVersion = ReadBlobByte(rpx);
  Header.MinorVersion = ReadBlobByte(rpx);
  Header.EncryptKey = ReadBlobLSBShort(rpx);
  Header.Reserved = ReadBlobLSBShort(rpx);
  if (Header.FileId != 0x435057FF || (Header.ProductType >> 8) != 0x16)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (Header.EncryptKey != 0)
    ThrowReaderException(CoderError, "EncryptedWPGImageFileNotSupported");
  rpx->columns = 1;
  rpx->rows = 1;
  rpx->colors = 0;
  ok = 0;
  BitmapHeader2.RotAngle = 0;
  switch (Header.FileType) {
  case 1: /* WPG level 1 */
    while (!EOFBlob(rpx)) /* object parser loop */ {
      (void)SeekBlob(rpx, Header.DataOffset, SEEK_SET);
      if (EOFBlob(rpx))
        break;
      Rec.RecType = (server = ReadBlobByte(rpx));
      if (server == EOF)
        break;
      Rd_WP_DWORD(rpx, &Rec.RecordLength);
      if (EOFBlob(rpx))
        break;
      Header.DataOffset = TellBlob(rpx) + Rec.RecordLength;
      switch (Rec.RecType) {
      case 0x0B: /* bitmap type 1 */
        BitmapHeader1.Width = ReadBlobLSBShort(rpx);
        BitmapHeader1.Height = ReadBlobLSBShort(rpx);
        if ((BitmapHeader1.Width == 0) || (BitmapHeader1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader1.Depth = ReadBlobLSBShort(rpx);
        BitmapHeader1.HorzRes = ReadBlobLSBShort(rpx);
        BitmapHeader1.VertRes = ReadBlobLSBShort(rpx);
        if (BitmapHeader1.HorzRes && BitmapHeader1.VertRes) {
          rpx->units = PixelsPerCentimeterResolution;
          rpx->resolution.opacity = BitmapHeader1.HorzRes / 470.0;
          rpx->resolution.ystep = BitmapHeader1.VertRes / 470.0;
        }
        rpx->columns = BitmapHeader1.Width;
        rpx->rows = BitmapHeader1.Height;
        ok = BitmapHeader1.Depth;
        goto UnpackRaster;
      case 0x0E: /*Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(rpx);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(rpx);
        rpx->colors = WPG_Palette.NumOfEntries;
        if (!AcquireImageColormap(rpx, rpx->colors, prcvind))
          goto NoMemory;
        for (server = WPG_Palette.StartIndex;
             server < (int)WPG_Palette.NumOfEntries; server++) {
          rpx->colormap[server].pdev =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(rpx));
          rpx->colormap[server].text =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(rpx));
          rpx->colormap[server].separate =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(rpx));
        }
        break;
      case 0x11: /* Start PS l1 */
        if (Rec.RecordLength > 8)
          rpx = ExtractPostscript(
              rpx, rowbytes, TellBlob(rpx) + 8,
              /* skip PS header in the wpg */ (ssize_t)Rec.RecordLength - 8,
              prcvind);
        break;
      case 0x14: /* bitmap type 2 */
        BitmapHeader2.RotAngle = ReadBlobLSBShort(rpx);
        BitmapHeader2.LowLeftX = ReadBlobLSBShort(rpx);
        BitmapHeader2.LowLeftY = ReadBlobLSBShort(rpx);
        BitmapHeader2.UpRightX = ReadBlobLSBShort(rpx);
        BitmapHeader2.UpRightY = ReadBlobLSBShort(rpx);
        BitmapHeader2.Width = ReadBlobLSBShort(rpx);
        BitmapHeader2.Height = ReadBlobLSBShort(rpx);
        if ((BitmapHeader2.Width == 0) || (BitmapHeader2.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader2.Depth = ReadBlobLSBShort(rpx);
        BitmapHeader2.HorzRes = ReadBlobLSBShort(rpx);
        BitmapHeader2.VertRes = ReadBlobLSBShort(rpx);
        rpx->units = PixelsPerCentimeterResolution;
        rpx->page.val =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightX) /
                           470.0);
        rpx->page.hdr =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightY) /
                           470.0);
        rpx->page.opacity = (int)(BitmapHeader2.LowLeftX / 470.0);
        rpx->page.ystep = (int)(BitmapHeader2.LowLeftX / 470.0);
        if (BitmapHeader2.HorzRes && BitmapHeader2.VertRes) {
          rpx->resolution.opacity = BitmapHeader2.HorzRes / 470.0;
          rpx->resolution.ystep = BitmapHeader2.VertRes / 470.0;
        }
        rpx->columns = BitmapHeader2.Width;
        rpx->rows = BitmapHeader2.Height;
        ok = BitmapHeader2.Depth;
      UnpackRaster:
        if ((rpx->colors == 0) && (ok != 24)) {
          rpx->colors = trx0 << ok;
          if (!AcquireImageColormap(rpx, rpx->colors, prcvind)) {
          NoMemory:
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          } /* printf("Load default colormap \n"); */
          for (server = 0; (server < (int)rpx->colors) && (server < 256);
               server++) {
            rpx->colormap[server].pdev =
                ScaleCharToQuantum(WPG1_Palette[server].Red);
            rpx->colormap[server].text =
                ScaleCharToQuantum(WPG1_Palette[server].Green);
            rpx->colormap[server].separate =
                ScaleCharToQuantum(WPG1_Palette[server].Blue);
          }
        } else {
          if (ok < 24)
            if ((rpx->colors < (trx0 << ok)) && (ok != 24))
              rpx->colormap = (PixelInfo *)ResizeQuantumMemory(
                  rpx->colormap, (size_t)(trx0 << ok), sizeof(*rpx->colormap));
        }
        if (ok == 1) {
          if (rpx->colormap[0].pdev == 0 && rpx->colormap[0].text == 0 &&
              rpx->colormap[0].separate == 0 && rpx->colormap[1].pdev == 0 &&
              rpx->colormap[1].text == 0 &&
              rpx->colormap[1].separate ==
                  0) { /* fix crippled monochrome palette */
            rpx->colormap[1].pdev = rpx->colormap[1].text =
                rpx->colormap[1].separate = QuantumRange;
          }
        }
        if (UnpackWPGRaster(rpx, ok, prcvind) <
            0) /* The raster cannot be unpacked */ {
        DecompressionFailed:
          ThrowReaderException(CoderError, "UnableToDecompressImage");
        }
        if (Rec.RecType == 0x14 && BitmapHeader2.RotAngle != 0 &&
            !rowbytes->ping) { /* flop command */
          if (BitmapHeader2.RotAngle & 0x8000) {
            Image *expr;
            expr = FlopImage(rpx, prcvind);
            if (expr != (Image *)NULL) {
              DuplicateBlob(expr, rpx);
              (void)RemoveLastImageFromList(&rpx);
              AppendImageToList(&rpx, expr);
            }
          } /* flip command */
          if (BitmapHeader2.RotAngle & 0x2000) {
            Image *af;
            af = FlipImage(rpx, prcvind);
            if (af != (Image *)NULL) {
              DuplicateBlob(af, rpx);
              (void)RemoveLastImageFromList(&rpx);
              AppendImageToList(&rpx, af);
            }
          } /* rotate command */
          if (BitmapHeader2.RotAngle & 0x0FFF) {
            Image *nbytes;
            nbytes =
                RotateImage(rpx, (BitmapHeader2.RotAngle & 0x0FFF), prcvind);
            if (nbytes != (Image *)NULL) {
              DuplicateBlob(nbytes, rpx);
              (void)RemoveLastImageFromList(&rpx);
              AppendImageToList(&rpx, nbytes);
            }
          }
        } /* Allocate next image structure. */
        AcquireNextImage(rowbytes, rpx, prcvind);
        rpx->depth = 8;
        if (rpx->next == (Image *)NULL)
          goto Finish;
        rpx = SyncNextImageInList(rpx);
        rpx->columns = rpx->rows = 0;
        rpx->colors = 0;
        break;
      case 0x1B: /* Postscript l2 */
        if (Rec.RecordLength > 0x3C)
          rpx = ExtractPostscript(
              rpx, rowbytes, TellBlob(rpx) + 0x3C,
              /* skip PS l2 header in the wpg */ (ssize_t)Rec.RecordLength -
                  0x3C,
              prcvind);
        break;
      }
    }
    break;
  case 2: /* WPG level 2 */
    (void)memset(CTM, 0, sizeof(CTM));
    StartWPG.PosSizePrecision = 0;
    while (!EOFBlob(rpx)) /* object parser loop */ {
      (void)SeekBlob(rpx, Header.DataOffset, SEEK_SET);
      if (EOFBlob(rpx))
        break;
      Rec2.Class = (server = ReadBlobByte(rpx));
      if (server == EOF)
        break;
      Rec2.RecType = (server = ReadBlobByte(rpx));
      if (server == EOF)
        break;
      Rd_WP_DWORD(rpx, &Rec2.Extension);
      Rd_WP_DWORD(rpx, &Rec2.RecordLength);
      if (EOFBlob(rpx))
        break;
      Header.DataOffset = TellBlob(rpx) + Rec2.RecordLength;
      switch (Rec2.RecType) {
      case 1:
        StartWPG.HorizontalUnits = ReadBlobLSBShort(rpx);
        StartWPG.VerticalUnits = ReadBlobLSBShort(rpx);
        StartWPG.PosSizePrecision = ReadBlobByte(rpx);
        break;
      case 0x0C: /* Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(rpx);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(rpx);
        rpx->colors = WPG_Palette.NumOfEntries;
        if (AcquireImageColormap(rpx, rpx->colors, prcvind) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (server = WPG_Palette.StartIndex;
             server < (int)WPG_Palette.NumOfEntries; server++) {
          rpx->colormap[server].pdev =
              ScaleCharToQuantum((char)ReadBlobByte(rpx));
          rpx->colormap[server].text =
              ScaleCharToQuantum((char)ReadBlobByte(rpx));
          rpx->colormap[server].separate =
              ScaleCharToQuantum((char)ReadBlobByte(rpx));
          (void)ReadBlobByte(rpx); /*Opacity??*/
        }
        break;
      case 0x0E:
        Bitmap2Header1.Width = ReadBlobLSBShort(rpx);
        Bitmap2Header1.Height = ReadBlobLSBShort(rpx);
        if ((Bitmap2Header1.Width == 0) || (Bitmap2Header1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        Bitmap2Header1.Depth = ReadBlobByte(rpx);
        Bitmap2Header1.Compression = ReadBlobByte(rpx);
        if (Bitmap2Header1.Compression > 1)
          continue; /*Unknown compression method */
        switch (Bitmap2Header1.Depth) {
        case 1:
          ok = 1;
          break;
        case 2:
          ok = 2;
          break;
        case 3:
          ok = 4;
          break;
        case 4:
          ok = 8;
          break;
        case 8:
          ok = 24;
          break;
        default:
          continue; /*Ignore raster with unknown depth*/
        }
        rpx->columns = Bitmap2Header1.Width;
        rpx->rows = Bitmap2Header1.Height;
        if ((rpx->colors == 0) && (ok != 24)) {
          size_t trx0;
          trx0 = 1;
          rpx->colors = trx0 << ok;
          if (!AcquireImageColormap(rpx, rpx->colors, prcvind))
            goto NoMemory;
        } else {
          if (ok < 24)
            if (rpx->colors < (trx0 << ok) && ok != 24)
              rpx->colormap = (PixelInfo *)ResizeQuantumMemory(
                  rpx->colormap, (size_t)(trx0 << ok), sizeof(*rpx->colormap));
        }
        switch (Bitmap2Header1.Compression) {
        case 0: /*Uncompressed raster*/ {
          bus = (ssize_t)((ok * rpx->columns + 7) / 8);
          BImgBuff = (unsigned char *)AcquireQuantumMemory((size_t)bus + 1,
                                                           sizeof(*BImgBuff));
          if (BImgBuff == (unsigned char *)NULL)
            goto NoMemory;
          for (server = 0; server < (ssize_t)rpx->rows; server++) {
            (void)ReadBlob(rpx, bus, BImgBuff);
            InsertRow(rpx, BImgBuff, server, ok, prcvind);
          }
          if (BImgBuff)
            BImgBuff = (unsigned char *)RelinquishMagickMemory(BImgBuff);
          ;
          break;
        }
        case 1: /*RLE for WPG2 */ {
          if (UnpackWPG2Raster(rpx, ok, prcvind) < 0)
            goto DecompressionFailed;
          break;
        }
        }
        if (CTM[0][0] < 0 && !rowbytes->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *expr;
          expr = FlopImage(rpx, prcvind);
          if (expr != (Image *)NULL) {
            DuplicateBlob(expr, rpx);
            (void)RemoveLastImageFromList(&rpx);
            AppendImageToList(&rpx, expr);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. Tx(0,0)=-1;      Tx(1,0)=0;   Tx(2,0)=0; Tx(0,1)= 0;      Tx(1,1)=1;
Tx(2,1)=0; Tx(0,2)=(WPG._2Rect.X_ur+WPG._2Rect.X_ll); Tx(1,2)=0;   Tx(2,2)=1; */
        }
        if (CTM[1][1] < 0 && !rowbytes->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *af;
          af = FlipImage(rpx, prcvind);
          if (af != (Image *)NULL) {
            DuplicateBlob(af, rpx);
            (void)RemoveLastImageFromList(&rpx);
            AppendImageToList(&rpx, af);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. float_matrix Tx(3,3); Tx(0,0)= 1;   Tx(1,0)= 0;   Tx(2,0)=0; Tx(0,1)=
0;   Tx(1,1)=-1;   Tx(2,1)=0; Tx(0,2)= 0;
Tx(1,2)=(WPG._2Rect.Y_ur+WPG._2Rect.Y_ll); Tx(2,2)=1; */
        }   /* Allocate next image structure. */
        AcquireNextImage(rowbytes, rpx, prcvind);
        rpx->depth = 8;
        if (rpx->next == (Image *)NULL)
          goto Finish;
        rpx = SyncNextImageInList(rpx);
        rpx->columns = rpx->rows = 1;
        rpx->colors = 0;
        break;
      case 0x12: /* Postscript WPG2*/
        server = ReadBlobLSBShort(rpx);
        if (Rec2.RecordLength > (unsigned int)server)
          rpx = ExtractPostscript(rpx, rowbytes, TellBlob(rpx) + server,
                                  /*skip PS header in the wpg2*/
                                  (ssize_t)(Rec2.RecordLength - server - 2),
                                  prcvind);
        break;
      case 0x1B: /*bitmap rectangle*/
        WPG2Flags = LoadWPG2Flags(rpx, StartWPG.PosSizePrecision, NULL, &CTM);
        (void)WPG2Flags;
        break;
      }
    }
    break;
  default: {
    ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
  }
  }
  shift = SetImageExtent(rpx, rpx->columns, rpx->rows, prcvind);
  if (shift == MagickFalse)
    return (DestroyImageList(rpx));
Finish:
  (void)CloseBlob(rpx);
  {
    Image *c;
    ssize_t rq_nvec = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    c = rpx;
    rpx = NULL;
    while (c != (Image *)NULL) {
      Image *seg = c;
      if ((c->rows == 0) || (c->columns == 0)) {
        c = c->previous;
        DeleteImageFromList(&seg);
      } else {
        rpx = c;
        c = c->previous;
      }
    } /*
Fix scene numbers.
*/
    for (c = rpx; c != (Image *)NULL; c = c->next)
      c->rq_nvec = (size_t)rq_nvec++;
  }
  if (rpx == (Image *)NULL)
    ThrowReaderException(CorruptImageError,
                         "ImageFileDoesNotContainAnyImageData");
  return (rpx);
}