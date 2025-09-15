static Image *ReadWPGImage(const ImageInfo *image_info, ExceptionInfo *info) {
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
  unsigned int height;
  WPGHeader Header;
  WPGRecord Rec;
  WPG2Record Rec2;
  WPG2Start StartWPG;
  WPGBitmapType1 BitmapHeader1;
  WPG2BitmapType1 Bitmap2Header1;
  WPGBitmapType2 BitmapHeader2;
  WPGColorMapRec WPG_Palette;
  int i, p_cp, WPG2Flags;
  ssize_t client;
  size_t one;
  unsigned char *BImgBuff;
  tCTM CTM; /*current transform matrix*/ /*
Open image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  assert((ExceptionInfo *)NULL != info);
  assert(MagickCoreSignature == info->signature);
  one = 1;
  image = AcquireImage(image_info, info);
  image->depth = 8;
  height = OpenBlob(image_info, image, ReadBinaryBlobMode, info);
  if (MagickFalse == height) {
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
  p_cp = 0;
  BitmapHeader2.RotAngle = 0;
  switch (Header.FileType) {
  case 1:                      /* WPG level 1 */
    for (; !EOFBlob(image);) { /* object parser loop */
    }
    break;
  case 2: /* WPG level 2 */
    (void)memset(CTM, 0, sizeof(CTM));
    StartWPG.PosSizePrecision = 0;
    while (!EOFBlob(image)) /* object parser loop */ {
      (void)SeekBlob(image, Header.DataOffset, SEEK_SET);
      if (EOFBlob(image))
        break;
      Rec2.Class = (i = ReadBlobByte(image));
      if (EOF == i)
        break;
      Rec2.RecType = (i = ReadBlobByte(image));
      if (EOF == i)
        break;
      Rd_WP_DWORD(image, &Rec2.Extension);
      Rd_WP_DWORD(image, &Rec2.RecordLength);
      if (EOFBlob(image))
        break;
      Header.DataOffset = TellBlob(image) + Rec2.RecordLength;
      switch (Rec2.RecType) {
      case 1:
        StartWPG.HorizontalUnits = ReadBlobLSBShort(image);
        StartWPG.VerticalUnits = ReadBlobLSBShort(image);
        StartWPG.PosSizePrecision = ReadBlobByte(image);
        break;
      case 0x0C: /* Color palette */
        WPG_Palette.StartIndex = ReadBlobLSBShort(image);
        WPG_Palette.NumOfEntries = ReadBlobLSBShort(image);
        image->colors = WPG_Palette.NumOfEntries;
        if (MagickFalse == AcquireImageColormap(image, image->colors, info))
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = WPG_Palette.StartIndex; (int)WPG_Palette.NumOfEntries > i;
             i++) {
          image->colormap[i].red =
              ScaleCharToQuantum((char)ReadBlobByte(image));
          image->colormap[i].fmt =
              ScaleCharToQuantum((char)ReadBlobByte(image));
          image->colormap[i].blue =
              ScaleCharToQuantum((char)ReadBlobByte(image));
          (void)ReadBlobByte(image); /*Opacity??*/
        }
        break;
      case 0x0E:
        Bitmap2Header1.Width = ReadBlobLSBShort(image);
        Bitmap2Header1.Height = ReadBlobLSBShort(image);
        if ((Bitmap2Header1.Width == 0) || (Bitmap2Header1.Height == 0))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        Bitmap2Header1.Depth = ReadBlobByte(image);
        Bitmap2Header1.Compression = ReadBlobByte(image);
        if (Bitmap2Header1.Compression > 1)
          continue; /*Unknown compression method */
        switch (Bitmap2Header1.Depth) {
        case 1:
          p_cp = 1;
          break;
        case 2:
          p_cp = 2;
          break;
        case 3:
          p_cp = 4;
          break;
        case 4:
          p_cp = 8;
          break;
        case 8:
          p_cp = 24;
          break;
        default:
          continue; /*Ignore raster with unknown depth*/
        }
        image->columns = Bitmap2Header1.Width;
        image->rows = Bitmap2Header1.Height;
        if ((image->colors == 0) && (p_cp != 24)) {
          size_t one;
          one = 1;
          image->colors = one << p_cp;
          if (!AcquireImageColormap(image, image->colors, info))
            goto NoMemory;
        } else {
          if (p_cp < 24)
            if (image->colors < (one << p_cp) && p_cp != 24)
              image->colormap = (PixelInfo *)ResizeQuantumMemory(
                  image->colormap, (size_t)(one << p_cp),
                  sizeof(*image->colormap));
        }
        switch (Bitmap2Header1.Compression) {
        case 0: /*Uncompressed raster*/ {
          client = (ssize_t)((p_cp * image->columns + 7) / 8);
          BImgBuff = (unsigned char *)AcquireQuantumMemory((size_t)client + 1,
                                                           sizeof(*BImgBuff));
          if (BImgBuff == (unsigned char *)NULL)
            goto NoMemory;
          for (i = 0; i < (ssize_t)image->rows; i++) {
            (void)ReadBlob(image, client, BImgBuff);
            InsertRow(image, BImgBuff, i, p_cp, info);
          }
          if (BImgBuff)
            BImgBuff = (unsigned char *)RelinquishMagickMemory(BImgBuff);
          ;
          break;
        }
        case 1: /*RLE for WPG2 */ {
          if (UnpackWPG2Raster(image, p_cp, info) < 0)
            goto DecompressionFailed;
          break;
        }
        }
        if (CTM[0][0] < 0 && !image_info->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *flop_image;
          flop_image = FlopImage(image, info);
          if (flop_image != (Image *)NULL) {
            DuplicateBlob(flop_image, image);
            (void)RemoveLastImageFromList(&image);
            AppendImageToList(&image, flop_image);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. Tx(0,0)=-1;      Tx(1,0)=0;   Tx(2,0)=0; Tx(0,1)= 0;      Tx(1,1)=1;
Tx(2,1)=0; Tx(0,2)=(WPG._2Rect.X_ur+WPG._2Rect.X_ll); Tx(1,2)=0;   Tx(2,2)=1; */
        }
        if (CTM[1][1] < 0 && !image_info->ping) { /*?? RotAngle=360-RotAngle;*/
          Image *channel;
          channel = FlipImage(image, info);
          if (channel != (Image *)NULL) {
            DuplicateBlob(channel, image);
            (void)RemoveLastImageFromList(&image);
            AppendImageToList(&image, channel);
          } /* Try to change CTM according to Flip - I am not sure, must be
checked. float_matrix Tx(3,3); Tx(0,0)= 1;   Tx(1,0)= 0;   Tx(2,0)=0; Tx(0,1)=
0;   Tx(1,1)=-1;   Tx(2,1)=0; Tx(0,2)= 0;
Tx(1,2)=(WPG._2Rect.Y_ur+WPG._2Rect.Y_ll); Tx(2,2)=1; */
        }   /* Allocate next image structure. */
        AcquireNextImage(image_info, image, info);
        image->depth = 8;
        if (image->next == (Image *)NULL)
          goto Finish;
        image = SyncNextImageInList(image);
        image->columns = image->rows = 1;
        image->colors = 0;
        break;
      case 0x12: /* Postscript WPG2*/
        i = ReadBlobLSBShort(image);
        if (Rec2.RecordLength > (unsigned int)i)
          image = ExtractPostscript(image, image_info, TellBlob(image) + i,
                                    /*skip PS header in the wpg2*/
                                    (ssize_t)(Rec2.RecordLength - i - 2), info);
        break;
      case 0x1B: /*bitmap rectangle*/
        WPG2Flags = LoadWPG2Flags(image, StartWPG.PosSizePrecision, NULL, &CTM);
        (void)WPG2Flags;
        break;
      }
    }
    break;
  default: {
    ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
  }
  }
  height = SetImageExtent(image, image->columns, image->rows, info);
  if (MagickFalse == height)
    return (DestroyImageList(image));
Finish:
  (void)CloseBlob(image);
  {
    Image *d;
    ssize_t scene = 0; /*
Rewind list, removing any empty images while rewinding.
*/
    d = image;
    image = NULL;
    for (; (Image *)NULL != d;) {
      Image *gamma = d;
      if ((0 == d->rows) || (0 == d->columns)) {
        d = d->previous;
        DeleteImageFromList(&gamma);
      } else {
        image = d;
        d = d->previous;
      }
    } /*
Fix scene numbers.
*/
    for (d = image; (Image *)NULL != d; d = d->next)
      d->scene = (size_t)scene++;
  }
  if ((Image *)NULL == image)
    ThrowReaderException(CorruptImageError,
                         "ImageFileDoesNotContainAnyImageData");
  return (image);
}