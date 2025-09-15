static Image *ReadWPGImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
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
  Image *req;
  unsigned int pages;
  WPGHeader Header;
  WPGRecord Rec;
  WPG2Record Rec2;
  WPG2Start StartWPG;
  WPGBitmapType1 BitmapHeader1;
  WPG2BitmapType1 Bitmap2Header1;
  WPGBitmapType2 BitmapHeader2;
  WPGColorMapRec WPG_Palette;
  int buf_len, bpp, WPG2Flags;
  ssize_t ldblk;
  size_t one;
  unsigned char *BImgBuff;
  tCTM CTM; /*current transform matrix*/ /*
Open image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  one = 1;
  req = AcquireImage(image_info, exception);
  req->depth = 8;
  pages = OpenBlob(image_info, req, ReadBinaryBlobMode, exception);
  if (pages == MagickFalse) {
    req = DestroyImageList(req);
    return ((Image *)NULL);
  } /*
Read WPG image.
*/
  Header.FileId = ReadBlobLSBLong(req);
  Header.DataOffset = (MagickOffsetType)ReadBlobLSBLong(req);
  Header.ProductType = ReadBlobLSBShort(req);
  Header.FileType = ReadBlobLSBShort(req);
  Header.MajorVersion = ReadBlobByte(req);
  Header.MinorVersion = ReadBlobByte(req);
  Header.EncryptKey = ReadBlobLSBShort(req);
  Header.Reserved = ReadBlobLSBShort(req);
  if (Header.FileId != 0x435057FF || (Header.ProductType >> 8) != 0x16)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (Header.EncryptKey != 0)
    ThrowReaderException(CoderError, "EncryptedWPGImageFileNotSupported");
  req->columns = 1;
  req->rows = 1;
  req->colors = 0;
  bpp = 0;
  BitmapHeader2.RotAngle = 0;
  switch (Header.FileType) {
  case 1: /* WPG level 1 */
    while (!EOFBlob(req)) /* object parser loop */ {
      (void)SeekBlob(req, Header.DataOffset, SEEK_SET);
      if (EOFBlob(req))
        break;
      Rec.RecType = (buf_len = ReadBlobByte(req));
      if (buf_len == EOF)
        break;
      Rd_WP_DWORD(req, &Rec.RecordLength);
      if (EOFBlob(req))
        break;
      Header.DataOffset = TellBlob(req) + Rec.RecordLength;
      switch (Rec.RecType) {
      case 0x0B: /* bitmap type 1 */
        BitmapHeader1.Width = ReadBlobLSBShort(req);
        BitmapHeader1.Height = ReadBlobLSBShort(req);
        if ((BitmapHeader1.Width == 0) || (BitmapHeader1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader1.Depth = ReadBlobLSBShort(req);
        BitmapHeader1.HorzRes = ReadBlobLSBShort(req);
        BitmapHeader1.VertRes = ReadBlobLSBShort(req);
        if (BitmapHeader1.HorzRes && BitmapHeader1.VertRes) {
          req->units = PixelsPerCentimeterResolution;
          req->resolution.nb = BitmapHeader1.HorzRes / 470.0;
          req->resolution.y = BitmapHeader1.VertRes / 470.0;
        }
        req->columns = BitmapHeader1.Width;
        req->rows = BitmapHeader1.Height;
        bpp = BitmapHeader1.Depth;
        goto UnpackRaster;
      case 0x0E: /*Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(req);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(req);
        req->colors = WPG_Palette.NumOfEntries;
        if (!AcquireImageColormap(req, req->colors, exception))
          goto NoMemory;
        for (buf_len = WPG_Palette.StartIndex;
             buf_len < (int)WPG_Palette.NumOfEntries; buf_len++) {
          req->colormap[buf_len].ref =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(req));
          req->colormap[buf_len].retval =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(req));
          req->colormap[buf_len].options =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(req));
        }
        break;
      case 0x11: /* Start PS l1 */
        if (Rec.RecordLength > 8)
          req = ExtractPostscript(
              req, image_info, TellBlob(req) + 8,
              /* skip PS header in the wpg */ (ssize_t)Rec.RecordLength - 8,
              exception);
        break;
      case 0x14: /* bitmap type 2 */
        BitmapHeader2.RotAngle = ReadBlobLSBShort(req);
        BitmapHeader2.LowLeftX = ReadBlobLSBShort(req);
        BitmapHeader2.LowLeftY = ReadBlobLSBShort(req);
        BitmapHeader2.UpRightX = ReadBlobLSBShort(req);
        BitmapHeader2.UpRightY = ReadBlobLSBShort(req);
        BitmapHeader2.Width = ReadBlobLSBShort(req);
        BitmapHeader2.Height = ReadBlobLSBShort(req);
        if ((BitmapHeader2.Width == 0) || (BitmapHeader2.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader2.Depth = ReadBlobLSBShort(req);
        BitmapHeader2.HorzRes = ReadBlobLSBShort(req);
        BitmapHeader2.VertRes = ReadBlobLSBShort(req);
        req->units = PixelsPerCentimeterResolution;
        req->page.width =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightX) /
                           470.0);
        req->page.gamma =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightY) /
                           470.0);
        req->page.nb = (int)(BitmapHeader2.LowLeftX / 470.0);
        req->page.y = (int)(BitmapHeader2.LowLeftX / 470.0);
        if (BitmapHeader2.HorzRes && BitmapHeader2.VertRes) {
          req->resolution.nb = BitmapHeader2.HorzRes / 470.0;
          req->resolution.y = BitmapHeader2.VertRes / 470.0;
        }
        req->columns = BitmapHeader2.Width;
        req->rows = BitmapHeader2.Height;
        bpp = BitmapHeader2.Depth;
      UnpackRaster:
        if ((req->colors == 0) && (bpp != 24)) {
          req->colors = one << bpp;
          if (!AcquireImageColormap(req, req->colors, exception)) {
          NoMemory:
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          } /* printf("Load default colormap \n"); */
          for (buf_len = 0; (buf_len < (int)req->colors) && (buf_len < 256);
               buf_len++) {
            req->colormap[buf_len].ref =
                ScaleCharToQuantum(WPG1_Palette[buf_len].Red);
            req->colormap[buf_len].retval =
                ScaleCharToQuantum(WPG1_Palette[buf_len].Green);
            req->colormap[buf_len].options =
                ScaleCharToQuantum(WPG1_Palette[buf_len].Blue);
          }
        } else {
          if (bpp < 24)
            if ((req->colors < (one << bpp)) && (bpp != 24))
              req->colormap = (PixelInfo *)ResizeQuantumMemory(
                  req->colormap, (size_t)(one << bpp), sizeof(*req->colormap));
        }
        if (bpp == 1) {
          if (req->colormap[0].ref == 0 && req->colormap[0].retval == 0 &&
              req->colormap[0].options == 0 && req->colormap[1].ref == 0 &&
              req->colormap[1].retval == 0 &&
              req->colormap[1].options ==
                  0) { /* fix crippled monochrome palette */
            req->colormap[1].ref = req->colormap[1].retval =
                req->colormap[1].options = QuantumRange;
          }
        }
        if (UnpackWPGRaster(req, bpp, exception) <
            0) /* The raster cannot be unpacked */ {
        DecompressionFailed:
          ThrowReaderException(CoderError, "UnableToDecompressImage");
        }
        if (Rec.RecType == 0x14 && BitmapHeader2.RotAngle != 0 &&
            !image_info->ping) { /* flop command */
          if (BitmapHeader2.RotAngle & 0x8000) {
            Image *flop_image;
            flop_image = FlopImage(req, exception);
            if (flop_image != (Image *)NULL) {
              DuplicateBlob(flop_image, req);
              (void)RemoveLastImageFromList(&req);
              AppendImageToList(&req, flop_image);
            }
          } /* flip command */
          if (BitmapHeader2.RotAngle & 0x2000) {
            Image *flip_image;
            flip_image = FlipImage(req, exception);
            if (flip_image != (Image *)NULL) {
              DuplicateBlob(flip_image, req);
              (void)RemoveLastImageFromList(&req);
              AppendImageToList(&req, flip_image);
            }
          } /* rotate command */
          if (BitmapHeader2.RotAngle & 0x0FFF) {
            Image *rotate_image;
            rotate_image =
                RotateImage(req, (BitmapHeader2.RotAngle & 0x0FFF), exception);
            if (rotate_image != (Image *)NULL) {
              DuplicateBlob(rotate_image, req);
              (void)RemoveLastImageFromList(&req);
              AppendImageToList(&req, rotate_image);
            }
          }
        } /* Allocate next image structure. */
        AcquireNextImage(image_info, req, exception);
        req->depth = 8;
        if (req->next == (Image *)NULL)
          goto Finish;
        req = SyncNextImageInList(req);
        req->columns = req->rows = 0;
        req->colors = 0;
        break;
      case 0x1B: /* Postscript l2 */
        if (Rec.RecordLength > 0x3C)
          req = ExtractPostscript(
              req, image_info, TellBlob(req) + 0x3C,
              /* skip PS l2 header in the wpg */ (ssize_t)Rec.RecordLength -
                  0x3C,
              exception);
        break;
      }
    }
    break;
  case 2: /* WPG level 2 */
    (void)memset(CTM, 0, sizeof(CTM));
    StartWPG.PosSizePrecision = 0;
    while (!EOFBlob(req)) /* object parser loop */ {
      (void)SeekBlob(req, Header.DataOffset, SEEK_SET);
      if (EOFBlob(req))
        break;
      Rec2.Class = (buf_len = ReadBlobByte(req));
      if (buf_len == EOF)
        break;
      Rec2.RecType = (buf_len = ReadBlobByte(req));
      if (buf_len == EOF)
        break;
      Rd_WP_DWORD(req, &Rec2.Extension);
      Rd_WP_DWORD(req, &Rec2.RecordLength);
      if (EOFBlob(req))
        break;
      Header.DataOffset = TellBlob(req) + Rec2.RecordLength;
      switch (Rec2.RecType) {
      case 1:
        StartWPG.HorizontalUnits = ReadBlobLSBShort(req);
        StartWPG.VerticalUnits = ReadBlobLSBShort(req);
        StartWPG.PosSizePrecision = ReadBlobByte(req);
        break;
      case 0x0C: /* Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(req);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(req);
        req->colors = WPG_Palette.NumOfEntries;
        if (AcquireImageColormap(req, req->colors, exception) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (buf_len = WPG_Palette.StartIndex;
             buf_len < (int)WPG_Palette.NumOfEntries; buf_len++) {
          req->colormap[buf_len].ref =
              ScaleCharToQuantum((char)ReadBlobByte(req));
          req->colormap[buf_len].retval =
              ScaleCharToQuantum((char)ReadBlobByte(req));
          req->colormap[buf_len].options =
              ScaleCharToQuantum((char)ReadBlobByte(req));
          (void)ReadBlobByte(req); /*Opacity??*/
        }
        break;
      case 0x0E:
        Bitmap2Header1.Width = ReadBlobLSBShort(req);
        Bitmap2Header1.Height = ReadBlobLSBShort(req);
        if ((Bitmap2Header1.Width == 0) || (Bitmap2Header1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        Bitmap2Header1.Depth = ReadBlobByte(req);
        Bitmap2Header1.Compression = ReadBlobByte(req);
        if (Bitmap2Header1.Compression > 1)
          continue; /*Unknown compression method */
        switch (Bitmap2Header1.Depth) {
        case 1:
          bpp = 1;
          break;
        case 2:
          bpp = 2;
          break;
        case 3:
          bpp = 4;
          break;
        case 4:
          bpp = 8;
          break;
        case 8:
          bpp = 24;
          break;
        default:
          continue; /*Ignore raster with unknown depth*/
        }
        req->columns = Bitmap2Header1.Width;
        req->rows = Bitmap2Header1.Height;
        if ((req->colors == 0) && (bpp != 24)) {
          size_t one;
          one = 1;
          req->colors = one << bpp;
          if (!AcquireImageColormap(req, req->colors, exception))
            goto NoMemory;
        } else {
          if (bpp < 24)
            if (req->colors < (one << bpp) && bpp != 24)
              req->colormap = (PixelInfo *)ResizeQuantumMemory(
                  req->colormap, (size_t)(one << bpp), sizeof(*req->colormap));
        }
        switch (Bitmap2Header1.Compression) {
        case 0: /*Uncompressed raster*/ {
          ldblk = (ssize_t)((bpp * req->columns + 7) / 8);
          BImgBuff = (unsigned char *)AcquireQuantumMemory((size_t)ldblk + 1,
                                                           sizeof(*BImgBuff));
          if (BImgBuff == (unsigned char *)NULL)
            goto NoMemory;
          for (buf_len = 0; buf_len < (ssize_t)req->rows; buf_len++) {
            (void)ReadBlob(req, ldblk, BImgBuff);
            InsertRow(req, BImgBuff, buf_len, bpp, exception);
          }
          if (BImgBuff)
            BImgBuff = (unsigned char *)RelinquishMagickMemory(BImgBuff);
          ;
          break;
        }
        case 1: /*RLE for WPG2 */ {
          if (UnpackWPG2Raster(req, bpp, exception) < 0)
            goto DecompressionFailed;
          break;
        }
        }
        if (CTM[0][0] < 0 && !image_info->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *flop_image;
          flop_image = FlopImage(req, exception);
          if (flop_image != (Image *)NULL) {
            DuplicateBlob(flop_image, req);
            (void)RemoveLastImageFromList(&req);
            AppendImageToList(&req, flop_image);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. Tx(0,0)=-1;      Tx(1,0)=0;   Tx(2,0)=0; Tx(0,1)= 0;      Tx(1,1)=1;
Tx(2,1)=0; Tx(0,2)=(WPG._2Rect.X_ur+WPG._2Rect.X_ll); Tx(1,2)=0;   Tx(2,2)=1; */
        }
        if (CTM[1][1] < 0 && !image_info->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *flip_image;
          flip_image = FlipImage(req, exception);
          if (flip_image != (Image *)NULL) {
            DuplicateBlob(flip_image, req);
            (void)RemoveLastImageFromList(&req);
            AppendImageToList(&req, flip_image);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. float_matrix Tx(3,3); Tx(0,0)= 1;   Tx(1,0)= 0;   Tx(2,0)=0; Tx(0,1)=
0;   Tx(1,1)=-1;   Tx(2,1)=0; Tx(0,2)= 0;
Tx(1,2)=(WPG._2Rect.Y_ur+WPG._2Rect.Y_ll); Tx(2,2)=1; */
        }   /* Allocate next image structure. */
        AcquireNextImage(image_info, req, exception);
        req->depth = 8;
        if (req->next == (Image *)NULL)
          goto Finish;
        req = SyncNextImageInList(req);
        req->columns = req->rows = 1;
        req->colors = 0;
        break;
      case 0x12: /* Postscript WPG2*/
        buf_len = ReadBlobLSBShort(req);
        if (Rec2.RecordLength > (unsigned int)buf_len)
          req = ExtractPostscript(req, image_info, TellBlob(req) + buf_len,
                                  /*skip PS header in the wpg2*/
                                  (ssize_t)(Rec2.RecordLength - buf_len - 2),
                                  exception);
        break;
      case 0x1B: /*bitmap rectangle*/
        WPG2Flags = LoadWPG2Flags(req, StartWPG.PosSizePrecision, NULL, &CTM);
        (void)WPG2Flags;
        break;
      }
    }
    break;
  default: {
    ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
  }
  }
  pages = SetImageExtent(req, req->columns, req->rows, exception);
  if (pages == MagickFalse)
    return (DestroyImageList(req));
Finish:
  (void)CloseBlob(req);
  {
    Image *im;
    ssize_t quantum = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    im = req;
    req = NULL;
    while (im != (Image *)NULL) {
      Image *alpha = im;
      if ((im->rows == 0) || (im->columns == 0)) {
        im = im->previous;
        DeleteImageFromList(&alpha);
      } else {
        req = im;
        im = im->previous;
      }
    } /*
Fix scene numbers.
*/
    for (im = req; im != (Image *)NULL; im = im->next)
      im->quantum = (size_t)quantum++;
  }
  if (req == (Image *)NULL)
    ThrowReaderException(CorruptImageError,
                         "ImageFileDoesNotContainAnyImageData");
  return (req);
}