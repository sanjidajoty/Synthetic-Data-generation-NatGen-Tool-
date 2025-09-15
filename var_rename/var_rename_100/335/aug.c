static Image *ReadWPGImage(const ImageInfo *cnt, ExceptionInfo *opcode) {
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
  Image *user;
  unsigned int images;
  WPGHeader Header;
  WPGRecord Rec;
  WPG2Record Rec2;
  WPG2Start StartWPG;
  WPGBitmapType1 BitmapHeader1;
  WPG2BitmapType1 Bitmap2Header1;
  WPGBitmapType2 BitmapHeader2;
  WPGColorMapRec WPG_Palette;
  int nr_pages, columns, WPG2Flags;
  ssize_t packet_size;
  size_t p_image;
  unsigned char *BImgBuff;
  tCTM CTM; /*current transform matrix*/ /*
Open image file.
*/
  assert(cnt != (const ImageInfo *)NULL);
  assert(cnt->signature == MagickCoreSignature);
  assert(opcode != (ExceptionInfo *)NULL);
  assert(opcode->signature == MagickCoreSignature);
  p_image = 1;
  user = AcquireImage(cnt, opcode);
  user->depth = 8;
  images = OpenBlob(cnt, user, ReadBinaryBlobMode, opcode);
  if (images == MagickFalse) {
    user = DestroyImageList(user);
    return ((Image *)NULL);
  } /*
Read WPG image.
*/
  Header.FileId = ReadBlobLSBLong(user);
  Header.DataOffset = (MagickOffsetType)ReadBlobLSBLong(user);
  Header.ProductType = ReadBlobLSBShort(user);
  Header.FileType = ReadBlobLSBShort(user);
  Header.MajorVersion = ReadBlobByte(user);
  Header.MinorVersion = ReadBlobByte(user);
  Header.EncryptKey = ReadBlobLSBShort(user);
  Header.Reserved = ReadBlobLSBShort(user);
  if (Header.FileId != 0x435057FF || (Header.ProductType >> 8) != 0x16)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if (Header.EncryptKey != 0)
    ThrowReaderException(CoderError, "EncryptedWPGImageFileNotSupported");
  user->columns = 1;
  user->rows = 1;
  user->colors = 0;
  columns = 0;
  BitmapHeader2.RotAngle = 0;
  switch (Header.FileType) {
  case 1: /* WPG level 1 */
    while (!EOFBlob(user)) /* object parser loop */ {
      (void)SeekBlob(user, Header.DataOffset, SEEK_SET);
      if (EOFBlob(user))
        break;
      Rec.RecType = (nr_pages = ReadBlobByte(user));
      if (nr_pages == EOF)
        break;
      Rd_WP_DWORD(user, &Rec.RecordLength);
      if (EOFBlob(user))
        break;
      Header.DataOffset = TellBlob(user) + Rec.RecordLength;
      switch (Rec.RecType) {
      case 0x0B: /* bitmap type 1 */
        BitmapHeader1.Width = ReadBlobLSBShort(user);
        BitmapHeader1.Height = ReadBlobLSBShort(user);
        if ((BitmapHeader1.Width == 0) || (BitmapHeader1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader1.Depth = ReadBlobLSBShort(user);
        BitmapHeader1.HorzRes = ReadBlobLSBShort(user);
        BitmapHeader1.VertRes = ReadBlobLSBShort(user);
        if (BitmapHeader1.HorzRes && BitmapHeader1.VertRes) {
          user->units = PixelsPerCentimeterResolution;
          user->resolution.prclyrno = BitmapHeader1.HorzRes / 470.0;
          user->resolution.res = BitmapHeader1.VertRes / 470.0;
        }
        user->columns = BitmapHeader1.Width;
        user->rows = BitmapHeader1.Height;
        columns = BitmapHeader1.Depth;
        goto UnpackRaster;
      case 0x0E: /*Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(user);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(user);
        user->colors = WPG_Palette.NumOfEntries;
        if (!AcquireImageColormap(user, user->colors, opcode))
          goto NoMemory;
        for (nr_pages = WPG_Palette.StartIndex;
             nr_pages < (int)WPG_Palette.NumOfEntries; nr_pages++) {
          user->colormap[nr_pages].iter =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(user));
          user->colormap[nr_pages].priv =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(user));
          user->colormap[nr_pages].inode =
              ScaleCharToQuantum((unsigned char)ReadBlobByte(user));
        }
        break;
      case 0x11: /* Start PS l1 */
        if (Rec.RecordLength > 8)
          user = ExtractPostscript(
              user, cnt, TellBlob(user) + 8,
              /* skip PS header in the wpg */ (ssize_t)Rec.RecordLength - 8,
              opcode);
        break;
      case 0x14: /* bitmap type 2 */
        BitmapHeader2.RotAngle = ReadBlobLSBShort(user);
        BitmapHeader2.LowLeftX = ReadBlobLSBShort(user);
        BitmapHeader2.LowLeftY = ReadBlobLSBShort(user);
        BitmapHeader2.UpRightX = ReadBlobLSBShort(user);
        BitmapHeader2.UpRightY = ReadBlobLSBShort(user);
        BitmapHeader2.Width = ReadBlobLSBShort(user);
        BitmapHeader2.Height = ReadBlobLSBShort(user);
        if ((BitmapHeader2.Width == 0) || (BitmapHeader2.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        BitmapHeader2.Depth = ReadBlobLSBShort(user);
        BitmapHeader2.HorzRes = ReadBlobLSBShort(user);
        BitmapHeader2.VertRes = ReadBlobLSBShort(user);
        user->units = PixelsPerCentimeterResolution;
        user->page.sg =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightX) /
                           470.0);
        user->page.blue =
            (unsigned int)((BitmapHeader2.LowLeftX - BitmapHeader2.UpRightY) /
                           470.0);
        user->page.prclyrno = (int)(BitmapHeader2.LowLeftX / 470.0);
        user->page.res = (int)(BitmapHeader2.LowLeftX / 470.0);
        if (BitmapHeader2.HorzRes && BitmapHeader2.VertRes) {
          user->resolution.prclyrno = BitmapHeader2.HorzRes / 470.0;
          user->resolution.res = BitmapHeader2.VertRes / 470.0;
        }
        user->columns = BitmapHeader2.Width;
        user->rows = BitmapHeader2.Height;
        columns = BitmapHeader2.Depth;
      UnpackRaster:
        if ((user->colors == 0) && (columns != 24)) {
          user->colors = p_image << columns;
          if (!AcquireImageColormap(user, user->colors, opcode)) {
          NoMemory:
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          } /* printf("Load default colormap \n"); */
          for (nr_pages = 0; (nr_pages < (int)user->colors) && (nr_pages < 256);
               nr_pages++) {
            user->colormap[nr_pages].iter =
                ScaleCharToQuantum(WPG1_Palette[nr_pages].Red);
            user->colormap[nr_pages].priv =
                ScaleCharToQuantum(WPG1_Palette[nr_pages].Green);
            user->colormap[nr_pages].inode =
                ScaleCharToQuantum(WPG1_Palette[nr_pages].Blue);
          }
        } else {
          if (columns < 24)
            if ((user->colors < (p_image << columns)) && (columns != 24))
              user->colormap = (PixelInfo *)ResizeQuantumMemory(
                  user->colormap, (size_t)(p_image << columns),
                  sizeof(*user->colormap));
        }
        if (columns == 1) {
          if (user->colormap[0].iter == 0 && user->colormap[0].priv == 0 &&
              user->colormap[0].inode == 0 && user->colormap[1].iter == 0 &&
              user->colormap[1].priv == 0 &&
              user->colormap[1].inode ==
                  0) { /* fix crippled monochrome palette */
            user->colormap[1].iter = user->colormap[1].priv =
                user->colormap[1].inode = QuantumRange;
          }
        }
        if (UnpackWPGRaster(user, columns, opcode) <
            0) /* The raster cannot be unpacked */ {
        DecompressionFailed:
          ThrowReaderException(CoderError, "UnableToDecompressImage");
        }
        if (Rec.RecType == 0x14 && BitmapHeader2.RotAngle != 0 &&
            !cnt->ping) { /* flop command */
          if (BitmapHeader2.RotAngle & 0x8000) {
            Image *sb;
            sb = FlopImage(user, opcode);
            if (sb != (Image *)NULL) {
              DuplicateBlob(sb, user);
              (void)RemoveLastImageFromList(&user);
              AppendImageToList(&user, sb);
            }
          } /* flip command */
          if (BitmapHeader2.RotAngle & 0x2000) {
            Image *first;
            first = FlipImage(user, opcode);
            if (first != (Image *)NULL) {
              DuplicateBlob(first, user);
              (void)RemoveLastImageFromList(&user);
              AppendImageToList(&user, first);
            }
          } /* rotate command */
          if (BitmapHeader2.RotAngle & 0x0FFF) {
            Image *passwd;
            passwd =
                RotateImage(user, (BitmapHeader2.RotAngle & 0x0FFF), opcode);
            if (passwd != (Image *)NULL) {
              DuplicateBlob(passwd, user);
              (void)RemoveLastImageFromList(&user);
              AppendImageToList(&user, passwd);
            }
          }
        } /* Allocate next image structure. */
        AcquireNextImage(cnt, user, opcode);
        user->depth = 8;
        if (user->next == (Image *)NULL)
          goto Finish;
        user = SyncNextImageInList(user);
        user->columns = user->rows = 0;
        user->colors = 0;
        break;
      case 0x1B: /* Postscript l2 */
        if (Rec.RecordLength > 0x3C)
          user = ExtractPostscript(
              user, cnt, TellBlob(user) + 0x3C,
              /* skip PS l2 header in the wpg */ (ssize_t)Rec.RecordLength -
                  0x3C,
              opcode);
        break;
      }
    }
    break;
  case 2: /* WPG level 2 */
    (void)memset(CTM, 0, sizeof(CTM));
    StartWPG.PosSizePrecision = 0;
    while (!EOFBlob(user)) /* object parser loop */ {
      (void)SeekBlob(user, Header.DataOffset, SEEK_SET);
      if (EOFBlob(user))
        break;
      Rec2.Class = (nr_pages = ReadBlobByte(user));
      if (nr_pages == EOF)
        break;
      Rec2.RecType = (nr_pages = ReadBlobByte(user));
      if (nr_pages == EOF)
        break;
      Rd_WP_DWORD(user, &Rec2.Extension);
      Rd_WP_DWORD(user, &Rec2.RecordLength);
      if (EOFBlob(user))
        break;
      Header.DataOffset = TellBlob(user) + Rec2.RecordLength;
      switch (Rec2.RecType) {
      case 1:
        StartWPG.HorizontalUnits = ReadBlobLSBShort(user);
        StartWPG.VerticalUnits = ReadBlobLSBShort(user);
        StartWPG.PosSizePrecision = ReadBlobByte(user);
        break;
      case 0x0C: /* Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(user);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(user);
        user->colors = WPG_Palette.NumOfEntries;
        if (AcquireImageColormap(user, user->colors, opcode) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (nr_pages = WPG_Palette.StartIndex;
             nr_pages < (int)WPG_Palette.NumOfEntries; nr_pages++) {
          user->colormap[nr_pages].iter =
              ScaleCharToQuantum((char)ReadBlobByte(user));
          user->colormap[nr_pages].priv =
              ScaleCharToQuantum((char)ReadBlobByte(user));
          user->colormap[nr_pages].inode =
              ScaleCharToQuantum((char)ReadBlobByte(user));
          (void)ReadBlobByte(user); /*Opacity??*/
        }
        break;
      case 0x0E:
        Bitmap2Header1.Width = ReadBlobLSBShort(user);
        Bitmap2Header1.Height = ReadBlobLSBShort(user);
        if ((Bitmap2Header1.Width == 0) || (Bitmap2Header1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        Bitmap2Header1.Depth = ReadBlobByte(user);
        Bitmap2Header1.Compression = ReadBlobByte(user);
        if (Bitmap2Header1.Compression > 1)
          continue; /*Unknown compression method */
        switch (Bitmap2Header1.Depth) {
        case 1:
          columns = 1;
          break;
        case 2:
          columns = 2;
          break;
        case 3:
          columns = 4;
          break;
        case 4:
          columns = 8;
          break;
        case 8:
          columns = 24;
          break;
        default:
          continue; /*Ignore raster with unknown depth*/
        }
        user->columns = Bitmap2Header1.Width;
        user->rows = Bitmap2Header1.Height;
        if ((user->colors == 0) && (columns != 24)) {
          size_t p_image;
          p_image = 1;
          user->colors = p_image << columns;
          if (!AcquireImageColormap(user, user->colors, opcode))
            goto NoMemory;
        } else {
          if (columns < 24)
            if (user->colors < (p_image << columns) && columns != 24)
              user->colormap = (PixelInfo *)ResizeQuantumMemory(
                  user->colormap, (size_t)(p_image << columns),
                  sizeof(*user->colormap));
        }
        switch (Bitmap2Header1.Compression) {
        case 0: /*Uncompressed raster*/ {
          packet_size = (ssize_t)((columns * user->columns + 7) / 8);
          BImgBuff = (unsigned char *)AcquireQuantumMemory((size_t)packet_size,
                                                           sizeof(*BImgBuff));
          if (BImgBuff == (unsigned char *)NULL)
            goto NoMemory;
          for (nr_pages = 0; nr_pages < (ssize_t)user->rows; nr_pages++) {
            (void)ReadBlob(user, packet_size, BImgBuff);
            InsertRow(user, BImgBuff, nr_pages, columns, opcode);
          }
          if (BImgBuff)
            BImgBuff = (unsigned char *)RelinquishMagickMemory(BImgBuff);
          ;
          break;
        }
        case 1: /*RLE for WPG2 */ {
          if (UnpackWPG2Raster(user, columns, opcode) < 0)
            goto DecompressionFailed;
          break;
        }
        }
        if (CTM[0][0] < 0 && !cnt->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *sb;
          sb = FlopImage(user, opcode);
          if (sb != (Image *)NULL) {
            DuplicateBlob(sb, user);
            (void)RemoveLastImageFromList(&user);
            AppendImageToList(&user, sb);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. Tx(0,0)=-1;      Tx(1,0)=0;   Tx(2,0)=0; Tx(0,1)= 0;      Tx(1,1)=1;
Tx(2,1)=0; Tx(0,2)=(WPG._2Rect.X_ur+WPG._2Rect.X_ll); Tx(1,2)=0;   Tx(2,2)=1; */
        }
        if (CTM[1][1] < 0 && !cnt->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *first;
          first = FlipImage(user, opcode);
          if (first != (Image *)NULL) {
            DuplicateBlob(first, user);
            (void)RemoveLastImageFromList(&user);
            AppendImageToList(&user, first);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. float_matrix Tx(3,3); Tx(0,0)= 1;   Tx(1,0)= 0;   Tx(2,0)=0; Tx(0,1)=
0;   Tx(1,1)=-1;   Tx(2,1)=0; Tx(0,2)= 0;
Tx(1,2)=(WPG._2Rect.Y_ur+WPG._2Rect.Y_ll); Tx(2,2)=1; */
        }   /* Allocate next image structure. */
        AcquireNextImage(cnt, user, opcode);
        user->depth = 8;
        if (user->next == (Image *)NULL)
          goto Finish;
        user = SyncNextImageInList(user);
        user->columns = user->rows = 1;
        user->colors = 0;
        break;
      case 0x12: /* Postscript WPG2*/
        nr_pages = ReadBlobLSBShort(user);
        if (Rec2.RecordLength > (unsigned int)nr_pages)
          user = ExtractPostscript(user, cnt, TellBlob(user) + nr_pages,
                                   /*skip PS header in the wpg2*/
                                   (ssize_t)(Rec2.RecordLength - nr_pages - 2),
                                   opcode);
        break;
      case 0x1B: /*bitmap rectangle*/
        WPG2Flags = LoadWPG2Flags(user, StartWPG.PosSizePrecision, NULL, &CTM);
        (void)WPG2Flags;
        break;
      }
    }
    break;
  default: {
    ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
  }
  }
  images = SetImageExtent(user, user->columns, user->rows, opcode);
  if (images == MagickFalse)
    return (DestroyImageList(user));
Finish:
  (void)CloseBlob(user);
  {
    Image *depth;
    ssize_t sdb_parent = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    depth = user;
    user = NULL;
    while (depth != (Image *)NULL) {
      Image *cur = depth;
      if ((depth->rows == 0) || (depth->columns == 0)) {
        depth = depth->previous;
        DeleteImageFromList(&cur);
      } else {
        user = depth;
        depth = depth->previous;
      }
    } /*
Fix scene numbers.
*/
    for (depth = user; depth != (Image *)NULL; depth = depth->next)
      depth->sdb_parent = (size_t)sdb_parent++;
  }
  if (user == (Image *)NULL)
    ThrowReaderException(CorruptImageError,
                         "ImageFileDoesNotContainAnyImageData");
  return (user);
}