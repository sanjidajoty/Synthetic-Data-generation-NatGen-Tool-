static Image *ReadDCMImage(const ImageInfo *types_size,
                           ExceptionInfo *scanline) {
  char success[MagickPathExtent], implicit_vr[MagickPathExtent],
      cmd[MagickPathExtent], dev[MagickPathExtent];
  DCMStreamInfo *hdr;
  Image *opacity;
  int *tv, ch, *rs, *format, header, *ptr;
  MagickBooleanType sv, dexdump, sp, iov, scene;
  MagickOffsetType ldblk;
  Quantum *env;
  register ssize_t stride, vda_name;
  register Quantum *tail;
  register unsigned char *output_len;
  size_t tlen, prev, port, bit, filename, in, sign, magick, unknown2, verdef,
      data_size, sa, blue_primary, trx0, avail_in, source;
  ssize_t scale, scan, si, mid, sk, need;
  unsigned char *sym_count;
  unsigned short image_view, unknown3; /*
Open image file.
*/
  assert(types_size != (const ImageInfo *)NULL);
  assert(types_size->signature == MagickCoreSignature);
  if (types_size->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", types_size->y1);
  assert(scanline != (ExceptionInfo *)NULL);
  assert(scanline->signature == MagickCoreSignature);
  opacity = AcquireImage(types_size, scanline);
  trx0 = OpenBlob(types_size, opacity, ReadBinaryBlobMode, scanline);
  if (trx0 == MagickFalse) {
    opacity = DestroyImageList(opacity);
    return ((Image *)NULL);
  }
  opacity->bit = 8UL;
  opacity->endian = LSBEndian; /*
Read DCM preamble.
*/
  hdr = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*hdr));
  if (hdr == (DCMStreamInfo *)NULL)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(hdr, 0, sizeof(*hdr));
  scale = ReadBlob(opacity, 128, (unsigned char *)cmd);
  if (scale != 128)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  scale = ReadBlob(opacity, 4, (unsigned char *)cmd);
  if ((scale != 4) || (LocaleNCompare(cmd, "DICM", 4) != 0)) {
    ldblk = SeekBlob(opacity, 0L, SEEK_SET);
    if (ldblk < 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  } /*
Read DCM Medical image.
*/
  (void)CopyMagickString(dev, "MONOCHROME1 ", MagickPathExtent);
  tlen = 8;
  prev = 1;
  sp = MagickFalse;
  sym_count = (unsigned char *)NULL;
  bit = 8;
  unknown3 = 0;
  success[2] = '\0';
  sv = MagickFalse;
  port = 0;
  ptr = (int *)NULL;
  rs = (int *)NULL;
  tv = (int *)NULL;
  format = (int *)NULL;
  filename = 0;
  magick = 255UL;
  sign = 0xffff;
  unknown2 = 1;
  scan = 0;
  si = 1;
  data_size = 1;
  env = (Quantum *)NULL;
  iov = MagickFalse;
  sa = (~0UL);
  blue_primary = 0;
  scene = MagickFalse;
  dexdump = MagickFalse;
  avail_in = 0;
  sk = 0;
  source = 0;
  for (image_view = 0; (image_view != 0x7FE0) || (unknown3 != 0x0010) ||
                       (iov != MagickFalse);) { /*
Read a group.
*/
    opacity->ldblk = (ssize_t)TellBlob(opacity);
    image_view = ReadBlobLSBShort(opacity);
    unknown3 = ReadBlobLSBShort(opacity);
    if ((image_view != 0x0002) && (opacity->endian == MSBEndian)) {
      image_view =
          (unsigned short)((image_view << 8) | ((image_view >> 8) & 0xFF));
      unknown3 = (unsigned short)((unknown3 << 8) | ((unknown3 >> 8) & 0xFF));
    }
    verdef = 0; /*
Find corresponding VR for this group and element.
*/
    for (stride = 0; group[stride].image_view < 0xffff; stride++)
      if ((image_view == group[stride].image_view) &&
          (unknown3 == group[stride].unknown3))
        break;
    (void)CopyMagickString(implicit_vr, group[stride].vr, MagickPathExtent);
    scale = ReadBlob(opacity, 2, (unsigned char *)success);
    if (scale != 2)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader"); /*
Check for "explicitness", but meta-file headers always explicit.
*/
    if ((sv == MagickFalse) && (image_view != 0x0002))
      sv = (isupper((unsigned char)*success) != MagickFalse) &&
                   (isupper((unsigned char)*(success + 1)) != MagickFalse)
               ? MagickTrue
               : MagickFalse;
    scene = ((image_view == 0x0002) && (dexdump == MagickFalse)) ||
                    (sv != MagickFalse)
                ? MagickTrue
                : MagickFalse;
    if ((scene != MagickFalse) && (strncmp(implicit_vr, "xs", 2) == 0))
      (void)CopyMagickString(implicit_vr, success, MagickPathExtent);
    if ((scene == MagickFalse) || (strncmp(implicit_vr, "!!", 2) == 0)) {
      ldblk = SeekBlob(opacity, (MagickOffsetType)-2, SEEK_CUR);
      if (ldblk < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      verdef = 4;
    } else { /*
Assume explicit type.
*/
      verdef = 2;
      if ((strncmp(success, "OB", 2) == 0) ||
          (strncmp(success, "UN", 2) == 0) ||
          (strncmp(success, "OW", 2) == 0) ||
          (strncmp(success, "SQ", 2) == 0)) {
        (void)ReadBlobLSBShort(opacity);
        verdef = 4;
      }
    }
    ch = 0;
    if (verdef == 4) {
      if (image_view == 0x0002)
        ch = ReadBlobLSBSignedLong(opacity);
      else
        ch = ReadBlobSignedLong(opacity);
    } else if (verdef == 2) {
      if (image_view == 0x0002)
        ch = ReadBlobLSBSignedShort(opacity);
      else
        ch = ReadBlobSignedShort(opacity);
    }
    verdef = 0;
    in = 1;
    if (ch != 0) {
      if ((strncmp(implicit_vr, "SS", 2) == 0) ||
          (strncmp(implicit_vr, "US", 2) == 0))
        verdef = 2;
      else if ((strncmp(implicit_vr, "UL", 2) == 0) ||
               (strncmp(implicit_vr, "SL", 2) == 0) ||
               (strncmp(implicit_vr, "FL", 2) == 0))
        verdef = 4;
      else if (strncmp(implicit_vr, "FD", 2) != 0)
        verdef = 1;
      else
        verdef = 8;
      if (ch != ~0)
        in = (size_t)ch / verdef;
      else { /*
Sequence and item of undefined length.
*/
        verdef = 0;
        in = 0;
      }
    }
    if (types_size->verbose != MagickFalse) { /*
Display Dicom info.
*/
      if (scene == MagickFalse)
        success[0] = '\0';
      for (stride = 0; group[stride].ns != (char *)NULL; stride++)
        if ((image_view == group[stride].image_view) &&
            (unknown3 == group[stride].unknown3))
          break;
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)opacity->ldblk, (long)in,
                             implicit_vr, success, (unsigned long)image_view,
                             (unsigned long)unknown3);
      if (group[stride].ns != (char *)NULL)
        (void)FormatLocaleFile(stdout, " %s", group[stride].ns);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((iov == MagickFalse) && (image_view == 0x7FE0) &&
        (unknown3 == 0x0010)) {
      if (types_size->verbose != MagickFalse)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    } /*
Allocate space and read an array.
*/
    sym_count = (unsigned char *)NULL;
    if ((in == 1) && (verdef == 1))
      ch = ReadBlobByte(opacity);
    else if ((in == 1) && (verdef == 2)) {
      if (image_view == 0x0002)
        ch = ReadBlobLSBSignedShort(opacity);
      else
        ch = ReadBlobSignedShort(opacity);
    } else if ((in == 1) && (verdef == 4)) {
      if (image_view == 0x0002)
        ch = ReadBlobLSBSignedLong(opacity);
      else
        ch = ReadBlobSignedLong(opacity);
    } else if ((verdef != 0) && (in != 0)) {
      if (~in >= 1)
        sym_count = (unsigned char *)AcquireQuantumMemory(
            in + 1, verdef * sizeof(*sym_count));
      if (sym_count == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      scale = ReadBlob(opacity, (size_t)verdef * in, sym_count);
      if (scale != (ssize_t)(verdef * in)) {
        if (types_size->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)scale, (int)verdef, (int)in,
                                 (int)image_view);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      sym_count[in * verdef] = '\0';
    } else if ((unsigned int)ch == 0xFFFFFFFFU) {
      iov = MagickTrue;
      continue;
    }
    if ((unsigned int)((image_view << 16) | unknown3) == 0xFFFEE0DD) {
      if (sym_count != (unsigned char *)NULL)
        sym_count = (unsigned char *)RelinquishMagickMemory(sym_count);
      iov = MagickFalse;
      continue;
    }
    if (iov != MagickFalse) {
      if (sym_count != (unsigned char *)NULL)
        sym_count = (unsigned char *)RelinquishMagickMemory(sym_count);
      continue;
    }
    switch (image_view) {
    case 0x0002: {
      switch (unknown3) {
      case 0x0010: {
        char transfer_syntax[MagickPathExtent]; /*
Transfer Syntax.
*/
        if ((ch == 0) && (dexdump == MagickFalse)) {
          dexdump = MagickTrue;
          (void)SeekBlob(opacity, (MagickOffsetType)0, SEEK_SET);
          image_view = 0;
          unknown3 = 0;
          if (types_size->verbose != MagickFalse)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *transfer_syntax = '\0';
        if (sym_count != (unsigned char *)NULL)
          (void)CopyMagickString(transfer_syntax, (char *)sym_count,
                                 MagickPathExtent);
        if (types_size->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)transfer_syntax);
        if (strncmp(transfer_syntax, "1.2.840.10008.1.2", 17) == 0) {
          int scale, ms, resp_buftype;
          resp_buftype = 1;
          ms = 0;
          if (strlen(transfer_syntax) > 17) {
            scale = sscanf(transfer_syntax + 17, ".%d.%d", &resp_buftype, &ms);
            if (scale < 1)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (resp_buftype) {
          case 1: {
            opacity->endian = LSBEndian;
            break;
          }
          case 2: {
            opacity->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((ms >= 80) && (ms <= 81))
              opacity->compression = JPEGCompression;
            else if ((ms >= 90) && (ms <= 93))
              opacity->compression = JPEG2000Compression;
            else
              opacity->compression = JPEGCompression;
            break;
          }
          case 5: {
            opacity->compression = RLECompression;
            break;
          }
          }
        }
        break;
      }
      default:
        break;
      }
      break;
    }
    case 0x0028: {
      switch (unknown3) {
      case 0x0002: { /*
Samples per pixel.
*/
        data_size = (size_t)ch;
        break;
      }
      case 0x0004: { /*
Photometric interpretation.
*/
        if (sym_count == (unsigned char *)NULL)
          break;
        for (stride = 0; stride < (ssize_t)MagickMin(in, MagickPathExtent - 1);
             stride++)
          dev[stride] = (char)sym_count[stride];
        dev[stride] = '\0';
        sp = LocaleCompare(dev, "MONOCHROME1 ") == 0 ? MagickTrue : MagickFalse;
        break;
      }
      case 0x0006: { /*
Planar configuration.
*/
        if (ch == 1)
          opacity->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: { /*
Number of frames.
*/
        if (sym_count == (unsigned char *)NULL)
          break;
        unknown2 = StringToUnsignedLong((char *)sym_count);
        break;
      }
      case 0x0010: { /*
Image rows.
*/
        filename = (size_t)ch;
        break;
      }
      case 0x0011: { /*
Image columns.
*/
        avail_in = (size_t)ch;
        break;
      }
      case 0x0100: { /*
Bits allocated.
*/
        tlen = (size_t)ch;
        prev = 1;
        if (ch > 8)
          prev = 2;
        bit = tlen;
        if (bit > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        magick = (1UL << tlen) - 1;
        break;
      }
      case 0x0101: { /*
Bits stored.
*/
        blue_primary = (size_t)ch;
        prev = 1;
        if (blue_primary > 8)
          prev = 2;
        bit = blue_primary;
        if (bit > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        magick = (1UL << blue_primary) - 1;
        sign = (size_t)GetQuantumRange(blue_primary);
        break;
      }
      case 0x0102: { /*
High bit.
*/
        break;
      }
      case 0x0103: { /*
Pixel representation.
*/
        sa = (size_t)ch;
        break;
      }
      case 0x1050: { /*
Visible pixel range: center.
*/
        if (sym_count != (unsigned char *)NULL)
          sk = (ssize_t)StringToLong((char *)sym_count);
        break;
      }
      case 0x1051: { /*
Visible pixel range: width.
*/
        if (sym_count != (unsigned char *)NULL)
          source = StringToUnsignedLong((char *)sym_count);
        break;
      }
      case 0x1052: { /*
Rescale intercept
*/
        if (sym_count != (unsigned char *)NULL)
          scan = (ssize_t)StringToLong((char *)sym_count);
        break;
      }
      case 0x1053: { /*
Rescale slope
*/
        if (sym_count != (unsigned char *)NULL)
          si = (ssize_t)StringToLong((char *)sym_count);
        break;
      }
      case 0x1200:
      case 0x3006: { /*
Populate graymap.
*/
        if (sym_count == (unsigned char *)NULL)
          break;
        port = (size_t)(in / prev);
        ch = (int)port;
        format = (int *)AcquireQuantumMemory((size_t)port, sizeof(*format));
        if (format == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (stride = 0; stride < (ssize_t)port; stride++)
          if (prev == 1)
            format[stride] = (int)sym_count[stride];
          else
            format[stride] = (int)((short *)sym_count)[stride];
        break;
      }
      case 0x1201: {
        unsigned short header; /*
Populate redmap.
*/
        if (sym_count == (unsigned char *)NULL)
          break;
        port = (size_t)(in / 2);
        ch = (int)port;
        ptr = (int *)AcquireQuantumMemory((size_t)port, sizeof(*ptr));
        if (ptr == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        output_len = sym_count;
        for (stride = 0; stride < (ssize_t)port; stride++) {
          if (opacity->endian == MSBEndian)
            header = (unsigned short)((*output_len << 8) | *(output_len + 1));
          else
            header = (unsigned short)(*output_len | (*(output_len + 1) << 8));
          ptr[stride] = (int)header;
          output_len += 2;
        }
        break;
      }
      case 0x1202: {
        unsigned short header; /*
Populate greenmap.
*/
        if (sym_count == (unsigned char *)NULL)
          break;
        port = (size_t)(in / 2);
        ch = (int)port;
        rs = (int *)AcquireQuantumMemory((size_t)port, sizeof(*rs));
        if (rs == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        output_len = sym_count;
        for (stride = 0; stride < (ssize_t)port; stride++) {
          if (opacity->endian == MSBEndian)
            header = (unsigned short)((*output_len << 8) | *(output_len + 1));
          else
            header = (unsigned short)(*output_len | (*(output_len + 1) << 8));
          rs[stride] = (int)header;
          output_len += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short header; /*
Populate bluemap.
*/
        if (sym_count == (unsigned char *)NULL)
          break;
        port = (size_t)(in / 2);
        ch = (int)port;
        tv = (int *)AcquireQuantumMemory((size_t)port, sizeof(*tv));
        if (tv == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        output_len = sym_count;
        for (stride = 0; stride < (ssize_t)port; stride++) {
          if (opacity->endian == MSBEndian)
            header = (unsigned short)((*output_len << 8) | *(output_len + 1));
          else
            header = (unsigned short)(*output_len | (*(output_len + 1) << 8));
          tv[stride] = (int)header;
          output_len += 2;
        }
        break;
      }
      default:
        break;
      }
      break;
    }
    case 0x2050: {
      switch (unknown3) {
      case 0x0020: {
        if ((sym_count != (unsigned char *)NULL) &&
            (strncmp((char *)sym_count, "INVERSE", 7) == 0))
          sp = MagickTrue;
        break;
      }
      default:
        break;
      }
      break;
    }
    default:
      break;
    }
    if (sym_count != (unsigned char *)NULL) {
      char *metadata;
      for (stride = 0; group[stride].ns != (char *)NULL; stride++)
        if ((image_view == group[stride].image_view) &&
            (unknown3 == group[stride].unknown3))
          break;
      if (group[stride].ns != (char *)NULL) {
        metadata = AcquireString("dcm:");
        (void)ConcatenateString(&metadata, group[stride].ns);
        for (stride = 0; stride < (ssize_t)MagickMax(in, 4); stride++)
          if (isprint((int)sym_count[stride]) == MagickFalse)
            break;
        if ((stride == (ssize_t)in) || (in > 4)) {
          (void)SubstituteString(&metadata, " ", "");
          (void)SetImageProperty(opacity, metadata, (char *)sym_count,
                                 scanline);
        }
        metadata = DestroyString(metadata);
      }
    }
    if (types_size->verbose != MagickFalse) {
      if (sym_count == (unsigned char *)NULL)
        (void)FormatLocaleFile(stdout, "%d\n", ch);
      else { /*
Display group data.
*/
        for (stride = 0; stride < (ssize_t)MagickMax(in, 4); stride++)
          if (isprint((int)sym_count[stride]) == MagickFalse)
            break;
        if ((stride != (ssize_t)in) && (in <= 4)) {
          ssize_t;
          ch = 0;
          for (= (ssize_t)in - 1; >= 0; --)
            ch = (256 * ch + sym_count[]);
          (void)FormatLocaleFile(stdout, "%d", ch);
        } else
          for (stride = 0; stride < (ssize_t)in; stride++)
            if (isprint((int)sym_count[stride]) != MagickFalse)
              (void)FormatLocaleFile(stdout, "%c", sym_count[stride]);
            else
              (void)FormatLocaleFile(stdout, "%c", '.');
        (void)FormatLocaleFile(stdout, "\n");
      }
    }
    if (sym_count != (unsigned char *)NULL)
      sym_count = (unsigned char *)RelinquishMagickMemory(sym_count);
    if (EOFBlob(opacity) != MagickFalse) {
      ThrowFileException(scanline, CorruptImageError, "UnexpectedEndOfFile",
                         opacity->y1);
      break;
    }
  }
  if ((avail_in == 0) || (filename == 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  opacity->columns = (size_t)avail_in;
  opacity->rows = (size_t)filename;
  if (sa == 0xffff)
    sa = (size_t)(blue_primary == 16 ? 1 : 0);
  if ((opacity->compression == JPEGCompression) ||
      (opacity->compression == JPEG2000Compression)) {
    Image *z2;
    ImageInfo *uint64_t;
    int sym;
    size_t in;
    unsigned int arg; /*
Read offset table.
*/
    for (stride = 0; stride < (ssize_t)hdr->remaining; stride++)
      (void)ReadBlobByte(opacity);
    arg = (ReadBlobLSBShort(opacity) << 16) | ReadBlobLSBShort(opacity);
    (void)arg;
    in = (size_t)ReadBlobLSBLong(opacity);
    hdr->offset_count = in >> 2;
    if (hdr->offset_count != 0) {
      MagickOffsetType ldblk;
      hdr->offsets = (ssize_t *)AcquireQuantumMemory(hdr->offset_count,
                                                     sizeof(*hdr->offsets));
      if (hdr->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (stride = 0; stride < (ssize_t)hdr->offset_count; stride++)
        hdr->offsets[stride] = (ssize_t)ReadBlobLSBSignedLong(opacity);
      ldblk = TellBlob(opacity);
      for (stride = 0; stride < (ssize_t)hdr->offset_count; stride++)
        hdr->offsets[stride] += ldblk;
    } /*
Handle non-native image formats.
*/
    uint64_t = CloneImageInfo(types_size);
    SetImageInfoBlob(uint64_t, (void *)NULL, 0);
    z2 = NewImageList();
    for (mid = 0; mid < (ssize_t)unknown2; mid++) {
      char y1[MagickPathExtent];
      const char *buf_len;
      FILE *pat;
      Image *jpeg_image;
      int compact_pixels;
      unsigned int arg;
      arg = (ReadBlobLSBShort(opacity) << 16) | ReadBlobLSBShort(opacity);
      in = (size_t)ReadBlobLSBLong(opacity);
      if (arg == 0xFFFEE0DD)
        break; /* sequence delimiter tag */
      if (arg != 0xFFFEE000)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      pat = (FILE *)NULL;
      compact_pixels = AcquireUniqueFileResource(y1);
      if (compact_pixels != -1)
        pat = fdopen(compact_pixels, "wb");
      if (pat == (FILE *)NULL) {
        (void)RelinquishUniqueFileResource(y1);
        ThrowFileException(scanline, FileOpenError,
                           "UnableToCreateTemporaryFile", y1);
        break;
      }
      for (; in != 0; in--) {
        sym = ReadBlobByte(opacity);
        if (sym == EOF) {
          ThrowFileException(scanline, CorruptImageError, "UnexpectedEndOfFile",
                             opacity->y1);
          break;
        }
        (void)fputc(sym, pat);
      }
      (void)fclose(pat);
      (void)FormatLocaleString(uint64_t->y1, MagickPathExtent, "jpeg:%s", y1);
      if (opacity->compression == JPEG2000Compression)
        (void)FormatLocaleString(uint64_t->y1, MagickPathExtent, "j2k:%s", y1);
      jpeg_image = ReadImage(uint64_t, scanline);
      if (jpeg_image != (Image *)NULL) {
        ResetImagePropertyIterator(opacity);
        buf_len = GetNextImageProperty(opacity);
        while (buf_len != (const char *)NULL) {
          (void)SetImageProperty(jpeg_image, buf_len,
                                 GetImageProperty(opacity, buf_len, scanline),
                                 scanline);
          buf_len = GetNextImageProperty(opacity);
        }
        AppendImageToList(&z2, jpeg_image);
      }
      (void)RelinquishUniqueFileResource(y1);
    }
    uint64_t = DestroyImageInfo(uint64_t);
    opacity = DestroyImage(opacity);
    return (GetFirstImageInList(z2));
  }
  if (bit != (1UL * MAGICKCORE_QUANTUM_DEPTH)) {
    QuantumAny range;
    size_t in; /*
Compute pixel scaling table.
*/
    in = (size_t)(GetQuantumRange(bit) + 1);
    env = (Quantum *)AcquireQuantumMemory(in, sizeof(*env));
    if (env == (Quantum *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    range = GetQuantumRange(bit);
    for (stride = 0; stride <= (ssize_t)GetQuantumRange(bit); stride++)
      env[stride] = ScaleAnyToQuantum((size_t)stride, range);
  }
  if (opacity->compression == RLECompression) {
    size_t in;
    unsigned int arg; /*
Read RLE offset table.
*/
    for (stride = 0; stride < (ssize_t)hdr->remaining; stride++)
      (void)ReadBlobByte(opacity);
    arg = (ReadBlobLSBShort(opacity) << 16) | ReadBlobLSBShort(opacity);
    (void)arg;
    in = (size_t)ReadBlobLSBLong(opacity);
    hdr->offset_count = in >> 2;
    if (hdr->offset_count != 0) {
      MagickOffsetType ldblk;
      hdr->offsets = (ssize_t *)AcquireQuantumMemory(hdr->offset_count,
                                                     sizeof(*hdr->offsets));
      if (hdr->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (stride = 0; stride < (ssize_t)hdr->offset_count; stride++)
        hdr->offsets[stride] = (ssize_t)ReadBlobLSBSignedLong(opacity);
      ldblk = TellBlob(opacity);
      for (stride = 0; stride < (ssize_t)hdr->offset_count; stride++)
        hdr->offsets[stride] += ldblk;
    }
  }
  for (mid = 0; mid < (ssize_t)unknown2; mid++) {
    if (types_size->ping != MagickFalse)
      break;
    opacity->columns = (size_t)avail_in;
    opacity->rows = (size_t)filename;
    opacity->bit = bit;
    trx0 = SetImageExtent(opacity, opacity->columns, opacity->rows, scanline);
    if (trx0 == MagickFalse)
      break;
    opacity->colorspace = RGBColorspace;
    if ((opacity->colormap == (PixelInfo *)NULL) && (data_size == 1)) {
      size_t inode;
      inode = 1;
      if (port == 0)
        port = inode << bit;
      if (AcquireImageColormap(opacity, inode << bit, scanline) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (ptr != (int *)NULL)
        for (stride = 0; stride < (ssize_t)port; stride++) {
          header = ptr[stride];
          if ((env != (Quantum *)NULL) && (header <= (int)magick))
            header = (int)env[header];
          opacity->colormap[stride].den = (MagickRealType)header;
        }
      if (rs != (int *)NULL)
        for (stride = 0; stride < (ssize_t)port; stride++) {
          header = rs[stride];
          if ((env != (Quantum *)NULL) && (header <= (int)magick))
            header = (int)env[header];
          opacity->colormap[stride].needle = (MagickRealType)header;
        }
      if (tv != (int *)NULL)
        for (stride = 0; stride < (ssize_t)port; stride++) {
          header = tv[stride];
          if ((env != (Quantum *)NULL) && (header <= (int)magick))
            header = (int)env[header];
          opacity->colormap[stride].unknown5 = (MagickRealType)header;
        }
      if (format != (int *)NULL)
        for (stride = 0; stride < (ssize_t)port; stride++) {
          header = format[stride];
          if ((env != (Quantum *)NULL) && (header <= (int)magick))
            header = (int)env[header];
          opacity->colormap[stride].den = (MagickRealType)header;
          opacity->colormap[stride].needle = (MagickRealType)header;
          opacity->colormap[stride].unknown5 = (MagickRealType)header;
        }
    }
    if (opacity->compression == RLECompression) {
      unsigned int arg; /*
Read RLE segment table.
*/
      for (stride = 0; stride < (ssize_t)hdr->remaining; stride++)
        (void)ReadBlobByte(opacity);
      arg = (ReadBlobLSBShort(opacity) << 16) | ReadBlobLSBShort(opacity);
      hdr->remaining = (size_t)ReadBlobLSBLong(opacity);
      if ((arg != 0xFFFEE000) || (hdr->remaining <= 64) ||
          (EOFBlob(opacity) != MagickFalse))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      hdr->scale = 0;
      hdr->segment_count = ReadBlobLSBLong(opacity);
      if (hdr->segment_count > 1) {
        prev = 1;
        bit = 8;
      }
      for (stride = 0; stride < 15; stride++)
        hdr->segments[stride] = (ssize_t)ReadBlobLSBSignedLong(opacity);
      hdr->remaining -= 64;
    }
    if ((data_size > 1) && (opacity->interlace == PlaneInterlace)) { /*
Convert Planar RGB DCM Medical image to pixel packets.
*/
      for (stride = 0; stride < (ssize_t)data_size; stride++) {
        for (need = 0; need < (ssize_t)opacity->rows; need++) {
          tail = GetAuthenticPixels(opacity, 0, need, opacity->columns, 1,
                                    scanline);
          if (tail == (Quantum *)NULL)
            break;
          for (vda_name = 0; vda_name < (ssize_t)opacity->columns; vda_name++) {
            switch ((int)stride) {
            case 0: {
              SetPixelRed(
                  opacity,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(hdr, opacity)),
                  tail);
              break;
            }
            case 1: {
              SetPixelGreen(
                  opacity,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(hdr, opacity)),
                  tail);
              break;
            }
            case 2: {
              SetPixelBlue(
                  opacity,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(hdr, opacity)),
                  tail);
              break;
            }
            case 3: {
              SetPixelAlpha(
                  opacity,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(hdr, opacity)),
                  tail);
              break;
            }
            default:
              break;
            }
            tail += GetPixelChannels(opacity);
          }
          if (SyncAuthenticPixels(opacity, scanline) == MagickFalse)
            break;
          if (opacity->previous == (Image *)NULL) {
            trx0 = SetImageProgress(opacity, LoadImageTag,
                                    (MagickOffsetType)need, opacity->rows);
            if (trx0 == MagickFalse)
              break;
          }
        }
      }
    } else {
      const char *unknown4;
      int i;
      PixelPacket infile; /*
Convert DCM Medical image to pixel packets.
*/
      i = 0;
      stride = 0;
      if ((sk != 0) && (source == 0))
        source = (size_t)sk;
      unknown4 = GetImageOption(types_size, "dcm:display-range");
      if (unknown4 != (const char *)NULL) {
        if (LocaleCompare(unknown4, "reset") == 0)
          source = 0;
      }
      (void)ResetMagickMemory(&infile, 0, sizeof(infile));
      for (need = 0; need < (ssize_t)opacity->rows; need++) {
        tail = QueueAuthenticPixels(opacity, 0, need, opacity->columns, 1,
                                    scanline);
        if (tail == (Quantum *)NULL)
          break;
        for (vda_name = 0; vda_name < (ssize_t)opacity->columns; vda_name++) {
          if (data_size == 1) {
            int columns;
            if (prev == 1)
              columns = sp != MagickFalse
                            ? ((int)magick - ReadDCMByte(hdr, opacity))
                            : ReadDCMByte(hdr, opacity);
            else if ((tlen != 12) || (blue_primary != 12)) {
              if (sa)
                columns = ReadDCMSignedShort(hdr, opacity);
              else
                columns = ReadDCMShort(hdr, opacity);
              if (sp != MagickFalse)
                columns = (int)magick - columns;
            } else {
              if ((stride & 0x01) != 0)
                columns = (ReadDCMByte(hdr, opacity) << 8) | i;
              else {
                columns = ReadDCMSignedShort(hdr, opacity);
                i = (int)(columns & 0x0f);
                columns >>= 4;
              }
              stride++;
            }
            header = (columns * si) + scan;
            if (source == 0) {
              if (sa == 1)
                header -= 32767;
            } else {
              ssize_t cur, priv;
              priv = (ssize_t)ceil((double)sk - (source - 1.0) / 2.0 - 0.5);
              cur = (ssize_t)floor((double)sk + (source - 1.0) / 2.0 + 0.5);
              if ((ssize_t)header <= priv)
                header = 0;
              else if ((ssize_t)header > cur)
                header = (int)magick;
              else
                header = (int)(magick *
                               (((header - sk - 0.5) / (source - 1)) + 0.5));
            }
            header &= sign;
            header =
                (int)ConstrainColormapIndex(opacity, (size_t)header, scanline);
            SetPixelIndex(opacity, (Quantum)header, tail);
            infile.den = (unsigned int)opacity->colormap[header].den;
            infile.needle = (unsigned int)opacity->colormap[header].needle;
            infile.unknown5 = (unsigned int)opacity->colormap[header].unknown5;
          } else {
            if (prev == 1) {
              infile.den = (unsigned int)ReadDCMByte(hdr, opacity);
              infile.needle = (unsigned int)ReadDCMByte(hdr, opacity);
              infile.unknown5 = (unsigned int)ReadDCMByte(hdr, opacity);
            } else {
              infile.den = ReadDCMShort(hdr, opacity);
              infile.needle = ReadDCMShort(hdr, opacity);
              infile.unknown5 = ReadDCMShort(hdr, opacity);
            }
            infile.den &= sign;
            infile.needle &= sign;
            infile.unknown5 &= sign;
            if (env != (Quantum *)NULL) {
              if (infile.den <= GetQuantumRange(bit))
                infile.den = env[infile.den];
              if (infile.needle <= GetQuantumRange(bit))
                infile.needle = env[infile.needle];
              if (infile.unknown5 <= GetQuantumRange(bit))
                infile.unknown5 = env[infile.unknown5];
            }
          }
          SetPixelRed(opacity, (Quantum)infile.den, tail);
          SetPixelGreen(opacity, (Quantum)infile.needle, tail);
          SetPixelBlue(opacity, (Quantum)infile.unknown5, tail);
          tail += GetPixelChannels(opacity);
        }
        if (SyncAuthenticPixels(opacity, scanline) == MagickFalse)
          break;
        if (opacity->previous == (Image *)NULL) {
          trx0 = SetImageProgress(opacity, LoadImageTag, (MagickOffsetType)need,
                                  opacity->rows);
          if (trx0 == MagickFalse)
            break;
        }
      }
      if (hdr->segment_count > 1)
        for (need = 0; need < (ssize_t)opacity->rows; need++) {
          tail = QueueAuthenticPixels(opacity, 0, need, opacity->columns, 1,
                                      scanline);
          if (tail == (Quantum *)NULL)
            break;
          for (vda_name = 0; vda_name < (ssize_t)opacity->columns; vda_name++) {
            if (data_size == 1) {
              int columns;
              if (prev == 1)
                columns = sp != MagickFalse
                              ? ((int)magick - ReadDCMByte(hdr, opacity))
                              : ReadDCMByte(hdr, opacity);
              else if ((tlen != 12) || (blue_primary != 12)) {
                columns = (int)(sp != MagickFalse
                                    ? (magick - ReadDCMShort(hdr, opacity))
                                    : ReadDCMShort(hdr, opacity));
                if (sa == 1)
                  columns = ((signed short)columns);
              } else {
                if ((stride & 0x01) != 0)
                  columns = (ReadDCMByte(hdr, opacity) << 8) | i;
                else {
                  columns = ReadDCMShort(hdr, opacity);
                  i = (int)(columns & 0x0f);
                  columns >>= 4;
                }
                stride++;
              }
              header = (columns * si) + scan;
              if (source == 0) {
                if (sa == 1)
                  header -= 32767;
              } else {
                ssize_t cur, priv;
                priv = (ssize_t)ceil((double)sk - (source - 1.0) / 2.0 - 0.5);
                cur = (ssize_t)floor((double)sk + (source - 1.0) / 2.0 + 0.5);
                if ((ssize_t)header <= priv)
                  header = 0;
                else if ((ssize_t)header > cur)
                  header = (int)magick;
                else
                  header = (int)(magick *
                                 (((header - sk - 0.5) / (source - 1)) + 0.5));
              }
              header &= sign;
              header = (int)ConstrainColormapIndex(opacity, (size_t)header,
                                                   scanline);
              SetPixelIndex(opacity,
                            (Quantum)(((size_t)GetPixelIndex(opacity, tail)) |
                                      (((size_t)header) << 8)),
                            tail);
              infile.den = (unsigned int)opacity->colormap[header].den;
              infile.needle = (unsigned int)opacity->colormap[header].needle;
              infile.unknown5 =
                  (unsigned int)opacity->colormap[header].unknown5;
            } else {
              if (prev == 1) {
                infile.den = (unsigned int)ReadDCMByte(hdr, opacity);
                infile.needle = (unsigned int)ReadDCMByte(hdr, opacity);
                infile.unknown5 = (unsigned int)ReadDCMByte(hdr, opacity);
              } else {
                infile.den = ReadDCMShort(hdr, opacity);
                infile.needle = ReadDCMShort(hdr, opacity);
                infile.unknown5 = ReadDCMShort(hdr, opacity);
              }
              infile.den &= sign;
              infile.needle &= sign;
              infile.unknown5 &= sign;
              if (env != (Quantum *)NULL) {
                infile.den = env[infile.den];
                infile.needle = env[infile.needle];
                infile.unknown5 = env[infile.unknown5];
              }
            }
            SetPixelRed(opacity,
                        (Quantum)(((size_t)GetPixelRed(opacity, tail)) |
                                  (((size_t)infile.den) << 8)),
                        tail);
            SetPixelGreen(opacity,
                          (Quantum)(((size_t)GetPixelGreen(opacity, tail)) |
                                    (((size_t)infile.needle) << 8)),
                          tail);
            SetPixelBlue(opacity,
                         (Quantum)(((size_t)GetPixelBlue(opacity, tail)) |
                                   (((size_t)infile.unknown5) << 8)),
                         tail);
            tail += GetPixelChannels(opacity);
          }
          if (SyncAuthenticPixels(opacity, scanline) == MagickFalse)
            break;
          if (opacity->previous == (Image *)NULL) {
            trx0 = SetImageProgress(opacity, LoadImageTag,
                                    (MagickOffsetType)need, opacity->rows);
            if (trx0 == MagickFalse)
              break;
          }
        }
    }
    if (SetImageGray(opacity, scanline) != MagickFalse)
      (void)SetImageColorspace(opacity, GRAYColorspace, scanline);
    if (EOFBlob(opacity) != MagickFalse) {
      ThrowFileException(scanline, CorruptImageError, "UnexpectedEndOfFile",
                         opacity->y1);
      break;
    } /*
Proceed to next image.
*/
    if (types_size->unknown2 != 0)
      if (opacity->mid >= (types_size->mid + types_size->unknown2 - 1))
        break;
    if (mid < (ssize_t)(unknown2 - 1)) { /*
Allocate next image structure.
*/
      AcquireNextImage(types_size, opacity, scanline);
      if (GetNextImageInList(opacity) == (Image *)NULL) {
        opacity = DestroyImageList(opacity);
        return ((Image *)NULL);
      }
      opacity = SyncNextImageInList(opacity);
      trx0 = SetImageProgress(opacity, LoadImagesTag, TellBlob(opacity),
                              GetBlobSize(opacity));
      if (trx0 == MagickFalse)
        break;
    }
  } /*
Free resources.
*/
  if (hdr->offsets != (ssize_t *)NULL)
    hdr->offsets = (ssize_t *)RelinquishMagickMemory(hdr->offsets);
  hdr = (DCMStreamInfo *)RelinquishMagickMemory(hdr);
  if (env != (Quantum *)NULL)
    env = (Quantum *)RelinquishMagickMemory(env);
  if (format != (int *)NULL)
    format = (int *)RelinquishMagickMemory(format);
  if (tv != (int *)NULL)
    tv = (int *)RelinquishMagickMemory(tv);
  if (rs != (int *)NULL)
    rs = (int *)RelinquishMagickMemory(rs);
  if (ptr != (int *)NULL)
    ptr = (int *)RelinquishMagickMemory(ptr);
  (void)CloseBlob(opacity);
  return (GetFirstImageInList(opacity));
}