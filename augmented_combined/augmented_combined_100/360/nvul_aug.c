static Image *ReadDCMImage(const ImageInfo *delta, ExceptionInfo *exception) {
  char red_primary[MagickPathExtent], link_shdr[MagickPathExtent],
      xid[MagickPathExtent], quantum_info[MagickPathExtent];
  DCMStreamInfo *af;
  Image *flags;
  int *subtype, red, *b, *file, cid, *marker;
  MagickBooleanType si, string, y1, version, test;
  MagickOffsetType mr;
  Quantum *scene;
  register ssize_t mm, unknown1;
  register Quantum *output_len;
  register unsigned char *number_colors;
  size_t run, blue_primary, i, val, verbose, src_size, ret, p, size_t,
      sin_family, indexes, old_bit_depth, sdb, request, found, pmt;
  ssize_t samples_per_pixel, in, shdr, pixel_value, tlen, s_len;
  unsigned char *arg;
  unsigned short dest, info;
  assert((const ImageInfo *)NULL != delta);
  assert(MagickCoreSignature == delta->signature);
  if (MagickFalse != delta->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", delta->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  flags = AcquireImage(delta, exception);
  request = OpenBlob(delta, flags, ReadBinaryBlobMode, exception);
  if (MagickFalse == request) {
    flags = DestroyImageList(flags);
    return ((Image *)NULL);
  }
  flags->val = 8UL;
  flags->endian = LSBEndian;
  af = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*af));
  if ((DCMStreamInfo *)NULL == af)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(af, 0, sizeof(*af));
  samples_per_pixel = ReadBlob(flags, 128, (unsigned char *)xid);
  if (128 != samples_per_pixel)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  samples_per_pixel = ReadBlob(flags, 4, (unsigned char *)xid);
  if ((4 != samples_per_pixel) || (0 != LocaleNCompare(xid, "DICM", 4))) {
    mr = SeekBlob(flags, 0L, SEEK_SET);
    if (0 > mr)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  (void)CopyMagickString(quantum_info, "MONOCHROME1 ", MagickPathExtent);
  run = 8;
  blue_primary = 1;
  y1 = MagickFalse;
  arg = (unsigned char *)NULL;
  val = 8;
  info = 0;
  red_primary[2] = '   \ 0 ';
  si = MagickFalse;
  i = 0;
  marker = (int *)NULL;
  b = (int *)NULL;
  subtype = (int *)NULL;
  file = (int *)NULL;
  verbose = 0;
  p = 255UL;
  ret = 0xffff;
  size_t = 1;
  in = 0;
  shdr = 1;
  indexes = 1;
  scene = (Quantum *)NULL;
  version = MagickFalse;
  old_bit_depth = (~0UL);
  sdb = 0;
  test = MagickFalse;
  string = MagickFalse;
  found = 0;
  tlen = 0;
  pmt = 0;
  for (dest = 0;
       (0x7FE0 != dest) || (0x0010 != info) || (MagickFalse != version);) {
    flags->mr = (ssize_t)TellBlob(flags);
    dest = ReadBlobLSBShort(flags);
    info = ReadBlobLSBShort(flags);
    if ((0x0002 != dest) && (MSBEndian == flags->endian)) {
      dest = (unsigned short)((dest << 8) | ((dest >> 8) & 0xFF));
      info = (unsigned short)((info << 8) | ((info >> 8) & 0xFF));
    }
    sin_family = 0;
    for (mm = 0; 0xffff > x[mm].dest; mm++)
      if ((x[mm].dest == dest) && (x[mm].info == info))
        break;
    (void)CopyMagickString(link_shdr, x[mm].vr, MagickPathExtent);
    samples_per_pixel = ReadBlob(flags, 2, (unsigned char *)red_primary);
    if (2 != samples_per_pixel)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((MagickFalse == si) && (0x0002 != dest))
      si = (MagickFalse != isupper((unsigned char)*red_primary)) &&
                   (MagickFalse != isupper((unsigned char)*(red_primary + 1)))
               ? MagickTrue
               : MagickFalse;
    test = ((0x0002 == dest) && (MagickFalse == string)) || (MagickFalse != si)
               ? MagickTrue
               : MagickFalse;
    if ((MagickFalse != test) && (0 == strncmp(link_shdr, "xs", 2)))
      (void)CopyMagickString(link_shdr, red_primary, MagickPathExtent);
    if ((MagickFalse == test) || (0 == strncmp(link_shdr, "!!", 2))) {
      mr = SeekBlob(flags, (MagickOffsetType)-2, SEEK_CUR);
      if (0 > mr)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      sin_family = 4;
    } else {
      sin_family = 2;
      if ((0 == strncmp(red_primary, "OB", 2)) ||
          (0 == strncmp(red_primary, "UN", 2)) ||
          (0 == strncmp(red_primary, "OW", 2)) ||
          (0 == strncmp(red_primary, "SQ", 2))) {
        (void)ReadBlobLSBShort(flags);
        sin_family = 4;
      }
    }
    red = 0;
    if (4 != sin_family)
      if (2 == sin_family) {
        if (0x0002 == dest)
          red = ReadBlobLSBSignedShort(flags);
        else
          red = ReadBlobSignedShort(flags);
      } else {
        if (0x0002 == dest)
          red = ReadBlobLSBSignedLong(flags);
        else
          red = ReadBlobSignedLong(flags);
      }
    sin_family = 0;
    src_size = 1;
    if (0 != red) {
      if ((0 == strncmp(link_shdr, "SS", 2)) ||
          (0 == strncmp(link_shdr, "US", 2)))
        sin_family = 2;
      else if ((0 == strncmp(link_shdr, "UL", 2)) ||
               (0 == strncmp(link_shdr, "SL", 2)) ||
               (0 == strncmp(link_shdr, "FL", 2)))
        sin_family = 4;
      else if (0 != strncmp(link_shdr, "FD", 2))
        sin_family = 1;
      else
        sin_family = 8;
      if (~0 != red)
        src_size = (size_t)red / sin_family;
      else {
        sin_family = 0;
        src_size = 0;
      }
    }
    if (MagickFalse != delta->verbose) {
      if (MagickFalse == test)
        red_primary[0] = '   \ 0 ';
      for (mm = 0; (char *)NULL != x[mm].second; mm++)
        if ((x[mm].dest == dest) && (x[mm].info == info))
          break;
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)flags->mr, (long)src_size,
                             link_shdr, red_primary, (unsigned long)dest,
                             (unsigned long)info);
      if ((char *)NULL != x[mm].second)
        (void)FormatLocaleFile(stdout, " %s", x[mm].second);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((MagickFalse == version) && (0x7FE0 == dest) && (0x0010 == info)) {
      if (MagickFalse != delta->verbose)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    }
    arg = (unsigned char *)NULL;
    if ((1 == src_size) && (1 == sin_family))
      red = ReadBlobByte(flags);
    else if ((1 == src_size) && (2 == sin_family)) {
      if (0x0002 == dest)
        red = ReadBlobLSBSignedShort(flags);
      else
        red = ReadBlobSignedShort(flags);
    } else if ((1 == src_size) && (4 == sin_family)) {
      if (0x0002 == dest)
        red = ReadBlobLSBSignedLong(flags);
      else
        red = ReadBlobSignedLong(flags);
    } else if ((0 != sin_family) && (0 != src_size)) {
      if (1 <= ~src_size)
        arg = (unsigned char *)AcquireQuantumMemory(src_size + 1,
                                                    sin_family * sizeof(*arg));
      if ((unsigned char *)NULL == arg)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      samples_per_pixel = ReadBlob(flags, (size_t)sin_family * src_size, arg);
      if ((ssize_t)(sin_family * src_size) != samples_per_pixel) {
        if (MagickFalse != delta->verbose)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)samples_per_pixel, (int)sin_family,
                                 (int)src_size, (int)dest);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      arg[src_size * sin_family] = '   \ 0 ';
    } else if (0xFFFFFFFFU == (unsigned int)red) {
      version = MagickTrue;
      continue;
    }
    if (0xFFFEE0DD == (unsigned int)((dest << 16) | info)) {
      if ((unsigned char *)NULL != arg)
        arg = (unsigned char *)RelinquishMagickMemory(arg);
      version = MagickFalse;
      continue;
    }
    if (MagickFalse != version) {
      if ((unsigned char *)NULL != arg)
        arg = (unsigned char *)RelinquishMagickMemory(arg);
      continue;
    }
    switch (dest) {
    case 0x0002: {
      switch (info) {
      case 0x0010: {
        char g[MagickPathExtent];
        if ((0 == red) && (MagickFalse == string)) {
          string = MagickTrue;
          (void)SeekBlob(flags, (MagickOffsetType)0, SEEK_SET);
          dest = 0;
          info = 0;
          if (MagickFalse != delta->verbose)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *g = '   \ 0 ';
        if ((unsigned char *)NULL != arg)
          (void)CopyMagickString(g, (char *)arg, MagickPathExtent);
        if (MagickFalse != delta->verbose)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)g);
        if (0 == strncmp(g, "1.2.840.10008.1.2", 17)) {
          int samples_per_pixel, plane, type;
          type = 1;
          plane = 0;
          if (17 < strlen(g)) {
            samples_per_pixel = sscanf(g + 17, ".%d.%d", &type, &plane);
            if (1 > samples_per_pixel)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (type) {
          case 1: {
            flags->endian = LSBEndian;
            break;
          }
          case 2: {
            flags->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((80 <= plane) && (81 >= plane))
              flags->compression = JPEGCompression;
            else if ((90 <= plane) && (93 >= plane))
              flags->compression = JPEG2000Compression;
            else
              flags->compression = JPEGCompression;
            break;
          }
          case 5: {
            flags->compression = RLECompression;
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
      switch (info) {
      case 0x0002: {
        indexes = (size_t)red;
        break;
      }
      case 0x0004: {
        if ((unsigned char *)NULL == arg)
          break;
        for (mm = 0; (ssize_t)MagickMin(src_size, MagickPathExtent - 1) > mm;
             mm++)
          quantum_info[mm] = (char)arg[mm];
        quantum_info[mm] = '   \ 0 ';
        y1 = 0 == LocaleCompare(quantum_info, "MONOCHROME1 ") ? MagickTrue
                                                              : MagickFalse;
        break;
      }
      case 0x0006: {
        if (1 == red)
          flags->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: {
        if ((unsigned char *)NULL == arg)
          break;
        size_t = StringToUnsignedLong((char *)arg);
        break;
      }
      case 0x0010: {
        verbose = (size_t)red;
        break;
      }
      case 0x0011: {
        found = (size_t)red;
        break;
      }
      case 0x0100: {
        run = (size_t)red;
        blue_primary = 1;
        if (8 < red)
          blue_primary = 2;
        val = run;
        if (32 < val)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        p = (1UL << run) - 1;
        break;
      }
      case 0x0101: {
        sdb = (size_t)red;
        blue_primary = 1;
        if (8 < sdb)
          blue_primary = 2;
        val = sdb;
        if (32 < val)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        p = (1UL << sdb) - 1;
        ret = (size_t)GetQuantumRange(sdb);
        break;
      }
      case 0x0102: {
        break;
      }
      case 0x0103: {
        old_bit_depth = (size_t)red;
        break;
      }
      case 0x1050: {
        if ((unsigned char *)NULL != arg)
          tlen = (ssize_t)StringToLong((char *)arg);
        break;
      }
      case 0x1051: {
        if ((unsigned char *)NULL != arg)
          pmt = StringToUnsignedLong((char *)arg);
        break;
      }
      case 0x1052: {
        if ((unsigned char *)NULL != arg)
          in = (ssize_t)StringToLong((char *)arg);
        break;
      }
      case 0x1053: {
        if ((unsigned char *)NULL != arg)
          shdr = (ssize_t)StringToLong((char *)arg);
        break;
      }
      case 0x1200:
      case 0x3006: {
        if ((unsigned char *)NULL == arg)
          break;
        i = (size_t)(src_size / blue_primary);
        red = (int)i;
        file = (int *)AcquireQuantumMemory((size_t)i, sizeof(*file));
        if ((int *)NULL == file)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        mm = 0;
        while ((ssize_t)i > mm) {
          if (1 != blue_primary)
            file[mm] = (int)((short *)arg)[mm];
          else
            file[mm] = (int)arg[mm];
          mm++;
        }
        break;
      }
      case 0x1201: {
        unsigned short cid;
        if ((unsigned char *)NULL == arg)
          break;
        i = (size_t)(src_size / 2);
        red = (int)i;
        marker = (int *)AcquireQuantumMemory((size_t)i, sizeof(*marker));
        if ((int *)NULL == marker)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        number_colors = arg;
        mm = 0;
        while ((ssize_t)i > mm) {
          if (MSBEndian != flags->endian)
            cid =
                (unsigned short)(*number_colors | (*(number_colors + 1) << 8));
          else
            cid =
                (unsigned short)((*number_colors << 8) | *(number_colors + 1));
          marker[mm] = (int)cid;
          number_colors += 2;
          mm++;
        }
        break;
      }
      case 0x1202: {
        unsigned short cid;
        if ((unsigned char *)NULL == arg)
          break;
        i = (size_t)(src_size / 2);
        red = (int)i;
        b = (int *)AcquireQuantumMemory((size_t)i, sizeof(*b));
        if ((int *)NULL == b)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        number_colors = arg;
        for (mm = 0; (ssize_t)i > mm; mm++) {
          if (MSBEndian != flags->endian)
            cid =
                (unsigned short)(*number_colors | (*(number_colors + 1) << 8));
          else
            cid =
                (unsigned short)((*number_colors << 8) | *(number_colors + 1));
          b[mm] = (int)cid;
          number_colors += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short cid;
        if ((unsigned char *)NULL == arg)
          break;
        i = (size_t)(src_size / 2);
        red = (int)i;
        subtype = (int *)AcquireQuantumMemory((size_t)i, sizeof(*subtype));
        if ((int *)NULL == subtype)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        number_colors = arg;
        for (mm = 0; (ssize_t)i > mm; mm++) {
          if (MSBEndian != flags->endian)
            cid =
                (unsigned short)(*number_colors | (*(number_colors + 1) << 8));
          else
            cid =
                (unsigned short)((*number_colors << 8) | *(number_colors + 1));
          subtype[mm] = (int)cid;
          number_colors += 2;
        }
        break;
      }
      default:
        break;
      }
      break;
    }
    case 0x2050: {
      switch (info) {
      case 0x0020: {
        if (((unsigned char *)NULL != arg) &&
            (0 == strncmp((char *)arg, "INVERSE", 7)))
          y1 = MagickTrue;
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
    if ((unsigned char *)NULL != arg) {
      char *unique_file;
      for (mm = 0; (char *)NULL != x[mm].second; mm++)
        if ((x[mm].dest == dest) && (x[mm].info == info))
          break;
      if ((char *)NULL != x[mm].second) {
        unique_file = AcquireString("dcm:");
        (void)ConcatenateString(&unique_file, x[mm].second);
        mm = 0;
        while ((ssize_t)MagickMax(src_size, 4) > mm) {
          if (MagickFalse == isprint((int)arg[mm]))
            break;
          mm++;
        }
        if (((ssize_t)src_size == mm) || (4 < src_size)) {
          (void)SubstituteString(&unique_file, " ", "");
          (void)SetImageProperty(flags, unique_file, (char *)arg, exception);
        }
        unique_file = DestroyString(unique_file);
      }
    }
    if (MagickFalse != delta->verbose) {
      if ((unsigned char *)NULL != arg) {
        mm = 0;
        while ((ssize_t)MagickMax(src_size, 4) > mm) {
          if (MagickFalse == isprint((int)arg[mm]))
            break;
          mm++;
        }
        if (((ssize_t)src_size != mm) && (4 >= src_size)) {
          ssize_t mask;
          red = 0;
          mask = (ssize_t)src_size - 1;
          while (0 <= mask) {
            red = (256 * red + arg[mask]);
            mask--;
          }
          (void)FormatLocaleFile(stdout, "%d", red);
        } else
          mm = 0;
        while ((ssize_t)src_size > mm) {
          if (MagickFalse == isprint((int)arg[mm]))
            (void)FormatLocaleFile(stdout, "%c", '   . ');
          else
            (void)FormatLocaleFile(stdout, "%c", arg[mm]);
          mm++;
        }
        (void)FormatLocaleFile(stdout, "\n");
      } else
        (void)FormatLocaleFile(stdout, "%d\n", red);
    }
    if ((unsigned char *)NULL != arg)
      arg = (unsigned char *)RelinquishMagickMemory(arg);
    if (MagickFalse != EOFBlob(flags)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         flags->filename);
      break;
    }
  }
  if ((0 == found) || (0 == verbose))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  flags->columns = (size_t)found;
  flags->rows = (size_t)verbose;
  if (0xffff == old_bit_depth)
    old_bit_depth = (size_t)(16 == sdb ? 1 : 0);
  if ((JPEGCompression == flags->compression) ||
      (JPEG2000Compression == flags->compression)) {
    Image *ldblk;
    ImageInfo *read_info;
    int stats;
    size_t src_size;
    unsigned int regs;
    for (mm = 0; (ssize_t)af->remaining > mm; mm++)
      (void)ReadBlobByte(flags);
    regs = (ReadBlobLSBShort(flags) << 16) | ReadBlobLSBShort(flags);
    (void)regs;
    src_size = (size_t)ReadBlobLSBLong(flags);
    af->offset_count = src_size >> 2;
    if (0 != af->offset_count) {
      MagickOffsetType mr;
      af->offsets = (ssize_t *)AcquireQuantumMemory(af->offset_count,
                                                    sizeof(*af->offsets));
      if ((ssize_t *)NULL == af->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      mm = 0;
      while ((ssize_t)af->offset_count > mm) {
        af->offsets[mm] = (ssize_t)ReadBlobLSBSignedLong(flags);
        mm++;
      }
      mr = TellBlob(flags);
      mm = 0;
      while ((ssize_t)af->offset_count > mm) {
        af->offsets[mm] += mr;
        mm++;
      }
    }
    read_info = CloneImageInfo(delta);
    SetImageInfoBlob(read_info, (void *)NULL, 0);
    ldblk = NewImageList();
    pixel_value = 0;
    while ((ssize_t)size_t > pixel_value) {
      char filename[MagickPathExtent];
      const char *size;
      FILE *ses;
      Image *jpeg_image;
      int resno;
      unsigned int regs;
      regs = (ReadBlobLSBShort(flags) << 16) | ReadBlobLSBShort(flags);
      src_size = (size_t)ReadBlobLSBLong(flags);
      if (0xFFFEE0DD == regs)
        break;
      if (0xFFFEE000 != regs)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      ses = (FILE *)NULL;
      resno = AcquireUniqueFileResource(filename);
      if (-1 != resno)
        ses = fdopen(resno, "wb");
      if ((FILE *)NULL == ses) {
        (void)RelinquishUniqueFileResource(filename);
        ThrowFileException(exception, FileOpenError,
                           "UnableToCreateTemporaryFile", filename);
        break;
      }
      for (; 0 != src_size; src_size--) {
        stats = ReadBlobByte(flags);
        if (EOF == stats) {
          ThrowFileException(exception, CorruptImageError,
                             "UnexpectedEndOfFile", flags->filename);
          break;
        }
        (void)fputc(stats, ses);
      }
      (void)fclose(ses);
      (void)FormatLocaleString(read_info->filename, MagickPathExtent, "jpeg:%s",
                               filename);
      if (JPEG2000Compression == flags->compression)
        (void)FormatLocaleString(read_info->filename, MagickPathExtent,
                                 "j2k:%s", filename);
      jpeg_image = ReadImage(read_info, exception);
      if ((Image *)NULL != jpeg_image) {
        ResetImagePropertyIterator(flags);
        size = GetNextImageProperty(flags);
        while ((const char *)NULL != size) {
          (void)SetImageProperty(jpeg_image, size,
                                 GetImageProperty(flags, size, exception),
                                 exception);
          size = GetNextImageProperty(flags);
        }
        AppendImageToList(&ldblk, jpeg_image);
      }
      (void)RelinquishUniqueFileResource(filename);
      pixel_value++;
    }
    read_info = DestroyImageInfo(read_info);
    flags = DestroyImage(flags);
    return (GetFirstImageInList(ldblk));
  }
  if ((1UL * MAGICKCORE_QUANTUM_DEPTH) != val) {
    QuantumAny rbin;
    size_t src_size;
    src_size = (size_t)(GetQuantumRange(val) + 1);
    scene = (Quantum *)AcquireQuantumMemory(src_size, sizeof(*scene));
    if ((Quantum *)NULL == scene)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    rbin = GetQuantumRange(val);
    for (mm = 0; (ssize_t)GetQuantumRange(val) >= mm; mm++)
      scene[mm] = ScaleAnyToQuantum((size_t)mm, rbin);
  }
  if (RLECompression == flags->compression) {
    size_t src_size;
    unsigned int regs;
    for (mm = 0; (ssize_t)af->remaining > mm; mm++)
      (void)ReadBlobByte(flags);
    regs = (ReadBlobLSBShort(flags) << 16) | ReadBlobLSBShort(flags);
    (void)regs;
    src_size = (size_t)ReadBlobLSBLong(flags);
    af->offset_count = src_size >> 2;
    if (0 != af->offset_count) {
      MagickOffsetType mr;
      af->offsets = (ssize_t *)AcquireQuantumMemory(af->offset_count,
                                                    sizeof(*af->offsets));
      if ((ssize_t *)NULL == af->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      mm = 0;
      while ((ssize_t)af->offset_count > mm) {
        af->offsets[mm] = (ssize_t)ReadBlobLSBSignedLong(flags);
        mm++;
      }
      mr = TellBlob(flags);
      mm = 0;
      while ((ssize_t)af->offset_count > mm) {
        af->offsets[mm] += mr;
        mm++;
      }
    }
  }
  for (pixel_value = 0; (ssize_t)size_t > pixel_value; pixel_value++) {
    if (MagickFalse != delta->ping)
      break;
    flags->columns = (size_t)found;
    flags->rows = (size_t)verbose;
    flags->val = val;
    request = SetImageExtent(flags, flags->columns, flags->rows, exception);
    if (MagickFalse == request)
      break;
    flags->colorspace = RGBColorspace;
    if (((PixelInfo *)NULL == flags->colormap) && (1 == indexes)) {
      size_t length;
      length = 1;
      if (0 == i)
        i = length << val;
      if (MagickFalse == AcquireImageColormap(flags, length << val, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if ((int *)NULL != marker)
        mm = 0;
      while ((ssize_t)i > mm) {
        cid = marker[mm];
        if (((Quantum *)NULL != scene) && ((int)p >= cid))
          cid = (int)scene[cid];
        flags->colormap[mm].pool = (MagickRealType)cid;
        mm++;
      }
      if ((int *)NULL != b)
        for (mm = 0; (ssize_t)i > mm; mm++) {
          cid = b[mm];
          if (((Quantum *)NULL != scene) && ((int)p >= cid))
            cid = (int)scene[cid];
          flags->colormap[mm].green = (MagickRealType)cid;
        }
      if ((int *)NULL != subtype)
        mm = 0;
      while ((ssize_t)i > mm) {
        cid = subtype[mm];
        if (((Quantum *)NULL != scene) && ((int)p >= cid))
          cid = (int)scene[cid];
        flags->colormap[mm].block = (MagickRealType)cid;
        mm++;
      }
      if ((int *)NULL != file)
        for (mm = 0; (ssize_t)i > mm; mm++) {
          cid = file[mm];
          if (((Quantum *)NULL != scene) && ((int)p >= cid))
            cid = (int)scene[cid];
          flags->colormap[mm].pool = (MagickRealType)cid;
          flags->colormap[mm].green = (MagickRealType)cid;
          flags->colormap[mm].block = (MagickRealType)cid;
        }
    }
    if (RLECompression == flags->compression) {
      unsigned int regs;
      mm = 0;
      while ((ssize_t)af->remaining > mm) {
        (void)ReadBlobByte(flags);
        mm++;
      }
      regs = (ReadBlobLSBShort(flags) << 16) | ReadBlobLSBShort(flags);
      af->remaining = (size_t)ReadBlobLSBLong(flags);
      if ((0xFFFEE000 != regs) || (64 >= af->remaining) ||
          (MagickFalse != EOFBlob(flags)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      af->samples_per_pixel = 0;
      af->segment_count = ReadBlobLSBLong(flags);
      if (1 < af->segment_count) {
        blue_primary = 1;
        val = 8;
      }
      mm = 0;
      while (15 > mm) {
        af->segments[mm] = (ssize_t)ReadBlobLSBSignedLong(flags);
        mm++;
      }
      af->remaining -= 64;
    }
    if ((1 < indexes) && (PlaneInterlace == flags->interlace)) {
      mm = 0;
      while ((ssize_t)indexes > mm) {
        for (s_len = 0; (ssize_t)flags->rows > s_len; s_len++) {
          output_len =
              GetAuthenticPixels(flags, 0, s_len, flags->columns, 1, exception);
          if ((Quantum *)NULL == output_len)
            break;
          for (unknown1 = 0; (ssize_t)flags->columns > unknown1; unknown1++) {
            switch ((int)mm) {
            case 0: {
              SetPixelRed(
                  flags,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(af, flags)),
                  output_len);
              break;
            }
            case 1: {
              SetPixelGreen(
                  flags,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(af, flags)),
                  output_len);
              break;
            }
            case 2: {
              SetPixelBlue(
                  flags,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(af, flags)),
                  output_len);
              break;
            }
            case 3: {
              SetPixelAlpha(
                  flags,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(af, flags)),
                  output_len);
              break;
            }
            default:
              break;
            }
            output_len += GetPixelChannels(flags);
          }
          if (MagickFalse == SyncAuthenticPixels(flags, exception))
            break;
          if ((Image *)NULL == flags->previous) {
            request = SetImageProgress(flags, LoadImageTag,
                                       (MagickOffsetType)s_len, flags->rows);
            if (MagickFalse == request)
              break;
          }
        }
        mm++;
      }
    } else {
      const char *start;
      int tmp2;
      PixelPacket cnt;
      tmp2 = 0;
      mm = 0;
      if ((0 != tlen) && (0 == pmt))
        pmt = (size_t)tlen;
      start = GetImageOption(delta, "dcm:display-range");
      if ((const char *)NULL != start) {
        if (0 == LocaleCompare(start, "reset"))
          pmt = 0;
      }
      (void)ResetMagickMemory(&cnt, 0, sizeof(cnt));
      for (s_len = 0; (ssize_t)flags->rows > s_len; s_len++) {
        output_len =
            QueueAuthenticPixels(flags, 0, s_len, flags->columns, 1, exception);
        if ((Quantum *)NULL == output_len)
          break;
        for (unknown1 = 0; (ssize_t)flags->columns > unknown1; unknown1++) {
          if (1 == indexes) {
            int v;
            if (1 == blue_primary)
              v = MagickFalse != y1 ? ((int)p - ReadDCMByte(af, flags))
                                    : ReadDCMByte(af, flags);
            else if ((12 != run) || (12 != sdb)) {
              if (old_bit_depth)
                v = ReadDCMSignedShort(af, flags);
              else
                v = ReadDCMShort(af, flags);
              if (MagickFalse != y1)
                v = (int)p - v;
            } else {
              if (0 != (mm & 0x01))
                v = (ReadDCMByte(af, flags) << 8) | tmp2;
              else {
                v = ReadDCMSignedShort(af, flags);
                tmp2 = (int)(v & 0x0f);
                v >>= 4;
              }
              mm++;
            }
            cid = (v * shdr) + in;
            if (0 == pmt) {
              if (1 == old_bit_depth)
                cid -= 32767;
            } else {
              ssize_t rpy, rq_iov;
              rq_iov = (ssize_t)ceil((double)tlen - (pmt - 1.0) / 2.0 - 0.5);
              rpy = (ssize_t)floor((double)tlen + (pmt - 1.0) / 2.0 + 0.5);
              if (rq_iov >= (ssize_t)cid)
                cid = 0;
              else if (rpy < (ssize_t)cid)
                cid = (int)p;
              else
                cid = (int)(p * (((cid - tlen - 0.5) / (pmt - 1)) + 0.5));
            }
            cid &= ret;
            cid = (int)ConstrainColormapIndex(flags, (size_t)cid, exception);
            SetPixelIndex(flags, (Quantum)cid, output_len);
            cnt.pool = (unsigned int)flags->colormap[cid].pool;
            cnt.green = (unsigned int)flags->colormap[cid].green;
            cnt.block = (unsigned int)flags->colormap[cid].block;
          } else {
            if (1 == blue_primary) {
              cnt.pool = (unsigned int)ReadDCMByte(af, flags);
              cnt.green = (unsigned int)ReadDCMByte(af, flags);
              cnt.block = (unsigned int)ReadDCMByte(af, flags);
            } else {
              cnt.pool = ReadDCMShort(af, flags);
              cnt.green = ReadDCMShort(af, flags);
              cnt.block = ReadDCMShort(af, flags);
            }
            cnt.pool &= ret;
            cnt.green &= ret;
            cnt.block &= ret;
            if ((Quantum *)NULL != scene) {
              if (GetQuantumRange(val) >= cnt.pool)
                cnt.pool = scene[cnt.pool];
              if (GetQuantumRange(val) >= cnt.green)
                cnt.green = scene[cnt.green];
              if (GetQuantumRange(val) >= cnt.block)
                cnt.block = scene[cnt.block];
            }
          }
          SetPixelRed(flags, (Quantum)cnt.pool, output_len);
          SetPixelGreen(flags, (Quantum)cnt.green, output_len);
          SetPixelBlue(flags, (Quantum)cnt.block, output_len);
          output_len += GetPixelChannels(flags);
        }
        if (MagickFalse == SyncAuthenticPixels(flags, exception))
          break;
        if ((Image *)NULL == flags->previous) {
          request = SetImageProgress(flags, LoadImageTag,
                                     (MagickOffsetType)s_len, flags->rows);
          if (MagickFalse == request)
            break;
        }
      }
      if (1 < af->segment_count)
        for (s_len = 0; (ssize_t)flags->rows > s_len; s_len++) {
          output_len = QueueAuthenticPixels(flags, 0, s_len, flags->columns, 1,
                                            exception);
          if ((Quantum *)NULL == output_len)
            break;
          unknown1 = 0;
          while ((ssize_t)flags->columns > unknown1) {
            if (1 == indexes) {
              int v;
              if (1 == blue_primary)
                v = MagickFalse != y1 ? ((int)p - ReadDCMByte(af, flags))
                                      : ReadDCMByte(af, flags);
              else if ((12 != run) || (12 != sdb)) {
                v = (int)(MagickFalse != y1 ? (p - ReadDCMShort(af, flags))
                                            : ReadDCMShort(af, flags));
                if (1 == old_bit_depth)
                  v = ((signed short)v);
              } else {
                if (0 != (mm & 0x01))
                  v = (ReadDCMByte(af, flags) << 8) | tmp2;
                else {
                  v = ReadDCMShort(af, flags);
                  tmp2 = (int)(v & 0x0f);
                  v >>= 4;
                }
                mm++;
              }
              cid = (v * shdr) + in;
              if (0 == pmt) {
                if (1 == old_bit_depth)
                  cid -= 32767;
              } else {
                ssize_t rpy, rq_iov;
                rq_iov = (ssize_t)ceil((double)tlen - (pmt - 1.0) / 2.0 - 0.5);
                rpy = (ssize_t)floor((double)tlen + (pmt - 1.0) / 2.0 + 0.5);
                if (rq_iov >= (ssize_t)cid)
                  cid = 0;
                else if (rpy < (ssize_t)cid)
                  cid = (int)p;
                else
                  cid = (int)(p * (((cid - tlen - 0.5) / (pmt - 1)) + 0.5));
              }
              cid &= ret;
              cid = (int)ConstrainColormapIndex(flags, (size_t)cid, exception);
              SetPixelIndex(
                  flags,
                  (Quantum)(((size_t)GetPixelIndex(flags, output_len)) |
                            (((size_t)cid) << 8)),
                  output_len);
              cnt.pool = (unsigned int)flags->colormap[cid].pool;
              cnt.green = (unsigned int)flags->colormap[cid].green;
              cnt.block = (unsigned int)flags->colormap[cid].block;
            } else {
              if (1 == blue_primary) {
                cnt.pool = (unsigned int)ReadDCMByte(af, flags);
                cnt.green = (unsigned int)ReadDCMByte(af, flags);
                cnt.block = (unsigned int)ReadDCMByte(af, flags);
              } else {
                cnt.pool = ReadDCMShort(af, flags);
                cnt.green = ReadDCMShort(af, flags);
                cnt.block = ReadDCMShort(af, flags);
              }
              cnt.pool &= ret;
              cnt.green &= ret;
              cnt.block &= ret;
              if ((Quantum *)NULL != scene) {
                cnt.pool = scene[cnt.pool];
                cnt.green = scene[cnt.green];
                cnt.block = scene[cnt.block];
              }
            }
            SetPixelRed(flags,
                        (Quantum)(((size_t)GetPixelRed(flags, output_len)) |
                                  (((size_t)cnt.pool) << 8)),
                        output_len);
            SetPixelGreen(flags,
                          (Quantum)(((size_t)GetPixelGreen(flags, output_len)) |
                                    (((size_t)cnt.green) << 8)),
                          output_len);
            SetPixelBlue(flags,
                         (Quantum)(((size_t)GetPixelBlue(flags, output_len)) |
                                   (((size_t)cnt.block) << 8)),
                         output_len);
            output_len += GetPixelChannels(flags);
            unknown1++;
          }
          if (MagickFalse == SyncAuthenticPixels(flags, exception))
            break;
          if ((Image *)NULL == flags->previous) {
            request = SetImageProgress(flags, LoadImageTag,
                                       (MagickOffsetType)s_len, flags->rows);
            if (MagickFalse == request)
              break;
          }
        }
    }
    if (MagickFalse != SetImageGray(flags, exception))
      (void)SetImageColorspace(flags, GRAYColorspace, exception);
    if (MagickFalse != EOFBlob(flags)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         flags->filename);
      break;
    }
    if (0 != delta->size_t)
      if ((delta->pixel_value + delta->size_t - 1) <= flags->pixel_value)
        break;
    if ((ssize_t)(size_t - 1) > pixel_value) {
      AcquireNextImage(delta, flags, exception);
      if ((Image *)NULL == GetNextImageInList(flags)) {
        flags = DestroyImageList(flags);
        return ((Image *)NULL);
      }
      flags = SyncNextImageInList(flags);
      request = SetImageProgress(flags, LoadImagesTag, TellBlob(flags),
                                 GetBlobSize(flags));
      if (MagickFalse == request)
        break;
    }
  }
  if ((ssize_t *)NULL != af->offsets)
    af->offsets = (ssize_t *)RelinquishMagickMemory(af->offsets);
  af = (DCMStreamInfo *)RelinquishMagickMemory(af);
  if ((Quantum *)NULL != scene)
    scene = (Quantum *)RelinquishMagickMemory(scene);
  if ((int *)NULL != file)
    file = (int *)RelinquishMagickMemory(file);
  if ((int *)NULL != subtype)
    subtype = (int *)RelinquishMagickMemory(subtype);
  if ((int *)NULL != b)
    b = (int *)RelinquishMagickMemory(b);
  if ((int *)NULL != marker)
    marker = (int *)RelinquishMagickMemory(marker);
  (void)CloseBlob(flags);
  return (GetFirstImageInList(flags));
}