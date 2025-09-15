static Image *ReadDCMImage(const ImageInfo *m, ExceptionInfo *exception) {
  char cnt[MagickPathExtent], implicit_vr[MagickPathExtent],
      str_start[MagickPathExtent], sections[MagickPathExtent];
  DCMStreamInfo *line;
  Image *indexes;
  int *env, mrb, *needle, *infile, unknown4, *rsp_iov;
  MagickBooleanType entries, tv, src, min_offset, im;
  MagickOffsetType nr_pages;
  Quantum *pdev;
  register ssize_t override, one;
  register Quantum *avail_in;
  register unsigned char *;
  size_t start, prcvind, level, info, inode, q, mode, x, bin, tv_sec, substrs,
      rc, msg, op, tile_width, trx0;
  ssize_t notification, position, first, sock, sdb_parent, index;
  unsigned char *w;
  unsigned short test, g; /*
Open image file.
*/
  assert(m != (const ImageInfo *)NULL);
  assert(m->signature == MagickCoreSignature);
  if (m->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", m->isum);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  indexes = AcquireImage(m, exception);
  op = OpenBlob(m, indexes, ReadBinaryBlobMode, exception);
  if (op == MagickFalse) {
    indexes = DestroyImageList(indexes);
    return ((Image *)NULL);
  }
  indexes->info = 8UL;
  indexes->endian = LSBEndian; /*
Read DCM preamble.
*/
  line = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*line));
  if (line == (DCMStreamInfo *)NULL)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(line, 0, sizeof(*line));
  notification = ReadBlob(indexes, 128, (unsigned char *)str_start);
  if (notification != 128)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  notification = ReadBlob(indexes, 4, (unsigned char *)str_start);
  if ((notification != 4) || (LocaleNCompare(str_start, "DICM", 4) != 0)) {
    nr_pages = SeekBlob(indexes, 0L, SEEK_SET);
    if (nr_pages < 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  } /*
Read DCM Medical image.
*/
  (void)CopyMagickString(sections, "MONOCHROME1 ", MagickPathExtent);
  start = 8;
  prcvind = 1;
  src = MagickFalse;
  w = (unsigned char *)NULL;
  info = 8;
  g = 0;
  cnt[2] = '\0';
  entries = MagickFalse;
  level = 0;
  rsp_iov = (int *)NULL;
  needle = (int *)NULL;
  env = (int *)NULL;
  infile = (int *)NULL;
  inode = 0;
  x = 255UL;
  mode = 0xffff;
  bin = 1;
  position = 0;
  first = 1;
  substrs = 1;
  pdev = (Quantum *)NULL;
  min_offset = MagickFalse;
  rc = (~0UL);
  msg = 0;
  im = MagickFalse;
  tv = MagickFalse;
  tile_width = 0;
  sdb_parent = 0;
  trx0 = 0;
  for (test = 0;
       (test != 0x7FE0) || (g != 0x0010) || (min_offset != MagickFalse);) { /*
Read a group.
*/
    indexes->nr_pages = (ssize_t)TellBlob(indexes);
    test = ReadBlobLSBShort(indexes);
    g = ReadBlobLSBShort(indexes);
    if ((test != 0x0002) && (indexes->endian == MSBEndian)) {
      test = (unsigned short)((test << 8) | ((test >> 8) & 0xFF));
      g = (unsigned short)((g << 8) | ((g >> 8) & 0xFF));
    }
    tv_sec = 0; /*
Find corresponding VR for this group and element.
*/
    for (override = 0; header[override].test < 0xffff; override++)
      if ((test == header[override].test) && (g == header[override].g))
        break;
    (void)CopyMagickString(implicit_vr, header[override].vr, MagickPathExtent);
    notification = ReadBlob(indexes, 2, (unsigned char *)cnt);
    if (notification != 2)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader"); /*
Check for "explicitness", but meta-file headers always explicit.
*/
    if ((entries == MagickFalse) && (test != 0x0002))
      entries = (isupper((unsigned char)*cnt) != MagickFalse) &&
                        (isupper((unsigned char)*(cnt + 1)) != MagickFalse)
                    ? MagickTrue
                    : MagickFalse;
    im = ((test == 0x0002) && (tv == MagickFalse)) || (entries != MagickFalse)
             ? MagickTrue
             : MagickFalse;
    if ((im != MagickFalse) && (strncmp(implicit_vr, "xs", 2) == 0))
      (void)CopyMagickString(implicit_vr, cnt, MagickPathExtent);
    if ((im == MagickFalse) || (strncmp(implicit_vr, "!!", 2) == 0)) {
      nr_pages = SeekBlob(indexes, (MagickOffsetType)-2, SEEK_CUR);
      if (nr_pages < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      tv_sec = 4;
    } else { /*
Assume explicit type.
*/
      tv_sec = 2;
      if ((strncmp(cnt, "OB", 2) == 0) || (strncmp(cnt, "UN", 2) == 0) ||
          (strncmp(cnt, "OW", 2) == 0) || (strncmp(cnt, "SQ", 2) == 0)) {
        (void)ReadBlobLSBShort(indexes);
        tv_sec = 4;
      }
    }
    mrb = 0;
    if (tv_sec == 4) {
      if (test == 0x0002)
        mrb = ReadBlobLSBSignedLong(indexes);
      else
        mrb = ReadBlobSignedLong(indexes);
    } else if (tv_sec == 2) {
      if (test == 0x0002)
        mrb = ReadBlobLSBSignedShort(indexes);
      else
        mrb = ReadBlobSignedShort(indexes);
    }
    tv_sec = 0;
    q = 1;
    if (mrb != 0) {
      if ((strncmp(implicit_vr, "SS", 2) == 0) ||
          (strncmp(implicit_vr, "US", 2) == 0))
        tv_sec = 2;
      else if ((strncmp(implicit_vr, "UL", 2) == 0) ||
               (strncmp(implicit_vr, "SL", 2) == 0) ||
               (strncmp(implicit_vr, "FL", 2) == 0))
        tv_sec = 4;
      else if (strncmp(implicit_vr, "FD", 2) != 0)
        tv_sec = 1;
      else
        tv_sec = 8;
      if (mrb != ~0)
        q = (size_t)mrb / tv_sec;
      else { /*
Sequence and item of undefined length.
*/
        tv_sec = 0;
        q = 0;
      }
    }
    if (m->verbose != MagickFalse) { /*
Display Dicom info.
*/
      if (im == MagickFalse)
        cnt[0] = '\0';
      for (override = 0; header[override].version_number != (char *)NULL;
           override++)
        if ((test == header[override].test) && (g == header[override].g))
          break;
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)indexes->nr_pages, (long)q,
                             implicit_vr, cnt, (unsigned long)test,
                             (unsigned long)g);
      if (header[override].version_number != (char *)NULL)
        (void)FormatLocaleFile(stdout, " %s", header[override].version_number);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((min_offset == MagickFalse) && (test == 0x7FE0) && (g == 0x0010)) {
      if (m->verbose != MagickFalse)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    } /*
Allocate space and read an array.
*/
    w = (unsigned char *)NULL;
    if ((q == 1) && (tv_sec == 1))
      mrb = ReadBlobByte(indexes);
    else if ((q == 1) && (tv_sec == 2)) {
      if (test == 0x0002)
        mrb = ReadBlobLSBSignedShort(indexes);
      else
        mrb = ReadBlobSignedShort(indexes);
    } else if ((q == 1) && (tv_sec == 4)) {
      if (test == 0x0002)
        mrb = ReadBlobLSBSignedLong(indexes);
      else
        mrb = ReadBlobSignedLong(indexes);
    } else if ((tv_sec != 0) && (q != 0)) {
      if (~q >= 1)
        w = (unsigned char *)AcquireQuantumMemory(q + 1, tv_sec * sizeof(*w));
      if (w == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      notification = ReadBlob(indexes, (size_t)tv_sec * q, w);
      if (notification != (ssize_t)(tv_sec * q)) {
        if (m->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)notification, (int)tv_sec, (int)q,
                                 (int)test);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      w[q * tv_sec] = '\0';
    } else if ((unsigned int)mrb == 0xFFFFFFFFU) {
      min_offset = MagickTrue;
      continue;
    }
    if ((unsigned int)((test << 16) | g) == 0xFFFEE0DD) {
      if (w != (unsigned char *)NULL)
        w = (unsigned char *)RelinquishMagickMemory(w);
      min_offset = MagickFalse;
      continue;
    }
    if (min_offset != MagickFalse) {
      if (w != (unsigned char *)NULL)
        w = (unsigned char *)RelinquishMagickMemory(w);
      continue;
    }
    switch (test) {
    case 0x0002: {
      switch (g) {
      case 0x0010: {
        char mask[MagickPathExtent]; /*
Transfer Syntax.
*/
        if ((mrb == 0) && (tv == MagickFalse)) {
          tv = MagickTrue;
          (void)SeekBlob(indexes, (MagickOffsetType)0, SEEK_SET);
          test = 0;
          g = 0;
          if (m->verbose != MagickFalse)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *mask = '\0';
        if (w != (unsigned char *)NULL)
          (void)CopyMagickString(mask, (char *)w, MagickPathExtent);
        if (m->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)mask);
        if (strncmp(mask, "1.2.840.10008.1.2", 17) == 0) {
          int notification, nc, old;
          old = 1;
          nc = 0;
          if (strlen(mask) > 17) {
            notification = sscanf(mask + 17, ".%d.%d", &old, &nc);
            if (notification < 1)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (old) {
          case 1: {
            indexes->endian = LSBEndian;
            break;
          }
          case 2: {
            indexes->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((nc >= 80) && (nc <= 81))
              indexes->compression = JPEGCompression;
            else if ((nc >= 90) && (nc <= 93))
              indexes->compression = JPEG2000Compression;
            else
              indexes->compression = JPEGCompression;
            break;
          }
          case 5: {
            indexes->compression = RLECompression;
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
      switch (g) {
      case 0x0002: { /*
Samples per pixel.
*/
        substrs = (size_t)mrb;
        break;
      }
      case 0x0004: { /*
Photometric interpretation.
*/
        for (override = 0;
             override < (ssize_t)MagickMin(q, MagickPathExtent - 1); override++)
          sections[override] = (char)w[override];
        sections[override] = '\0';
        src = LocaleCompare(sections, "MONOCHROME1 ") == 0 ? MagickTrue
                                                           : MagickFalse;
        break;
      }
      case 0x0006: { /*
Planar configuration.
*/
        if (mrb == 1)
          indexes->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: { /*
Number of frames.
*/
        bin = StringToUnsignedLong((char *)w);
        break;
      }
      case 0x0010: { /*
Image rows.
*/
        inode = (size_t)mrb;
        break;
      }
      case 0x0011: { /*
Image columns.
*/
        tile_width = (size_t)mrb;
        break;
      }
      case 0x0100: { /*
Bits allocated.
*/
        start = (size_t)mrb;
        prcvind = 1;
        if (mrb > 8)
          prcvind = 2;
        info = start;
        if (info > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        x = (1UL << start) - 1;
        break;
      }
      case 0x0101: { /*
Bits stored.
*/
        msg = (size_t)mrb;
        prcvind = 1;
        if (msg > 8)
          prcvind = 2;
        info = msg;
        if (info > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        x = (1UL << msg) - 1;
        mode = (size_t)GetQuantumRange(msg);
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
        rc = (size_t)mrb;
        break;
      }
      case 0x1050: { /*
Visible pixel range: center.
*/
        if (w != (unsigned char *)NULL)
          sdb_parent = (ssize_t)StringToLong((char *)w);
        break;
      }
      case 0x1051: { /*
Visible pixel range: width.
*/
        if (w != (unsigned char *)NULL)
          trx0 = StringToUnsignedLong((char *)w);
        break;
      }
      case 0x1052: { /*
Rescale intercept
*/
        if (w != (unsigned char *)NULL)
          position = (ssize_t)StringToLong((char *)w);
        break;
      }
      case 0x1053: { /*
Rescale slope
*/
        if (w != (unsigned char *)NULL)
          first = (ssize_t)StringToLong((char *)w);
        break;
      }
      case 0x1200:
      case 0x3006: { /*
Populate graymap.
*/
        if (w == (unsigned char *)NULL)
          break;
        level = (size_t)(q / prcvind);
        mrb = (int)level;
        infile = (int *)AcquireQuantumMemory((size_t)level, sizeof(*infile));
        if (infile == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (override = 0; override < (ssize_t)level; override++)
          if (prcvind == 1)
            infile[override] = (int)w[override];
          else
            infile[override] = (int)((short *)w)[override];
        break;
      }
      case 0x1201: {
        unsigned short unknown4; /*
Populate redmap.
*/
        if (w == (unsigned char *)NULL)
          break;
        level = (size_t)(q / 2);
        mrb = (int)level;
        rsp_iov = (int *)AcquireQuantumMemory((size_t)level, sizeof(*rsp_iov));
        if (rsp_iov == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        = w;
        for (override = 0; override < (ssize_t)level; override++) {
          if (indexes->endian == MSBEndian)
            unknown4 = (unsigned short)((* << 8) | *(+1));
          else
            unknown4 = (unsigned short)(* | (*(+1) << 8));
          rsp_iov[override] = (int)unknown4;
          += 2;
        }
        break;
      }
      case 0x1202: {
        unsigned short unknown4; /*
Populate greenmap.
*/
        if (w == (unsigned char *)NULL)
          break;
        level = (size_t)(q / 2);
        mrb = (int)level;
        needle = (int *)AcquireQuantumMemory((size_t)level, sizeof(*needle));
        if (needle == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        = w;
        for (override = 0; override < (ssize_t)level; override++) {
          if (indexes->endian == MSBEndian)
            unknown4 = (unsigned short)((* << 8) | *(+1));
          else
            unknown4 = (unsigned short)(* | (*(+1) << 8));
          needle[override] = (int)unknown4;
          += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short unknown4; /*
Populate bluemap.
*/
        if (w == (unsigned char *)NULL)
          break;
        level = (size_t)(q / 2);
        mrb = (int)level;
        env = (int *)AcquireQuantumMemory((size_t)level, sizeof(*env));
        if (env == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        = w;
        for (override = 0; override < (ssize_t)level; override++) {
          if (indexes->endian == MSBEndian)
            unknown4 = (unsigned short)((* << 8) | *(+1));
          else
            unknown4 = (unsigned short)(* | (*(+1) << 8));
          env[override] = (int)unknown4;
          += 2;
        }
        break;
      }
      default:
        break;
      }
      break;
    }
    case 0x2050: {
      switch (g) {
      case 0x0020: {
        if ((w != (unsigned char *)NULL) &&
            (strncmp((char *)w, "INVERSE", 7) == 0))
          src = MagickTrue;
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
    if (w != (unsigned char *)NULL) {
      char *shift;
      for (override = 0; header[override].version_number != (char *)NULL;
           override++)
        if ((test == header[override].test) && (g == header[override].g))
          break;
      if (header[override].version_number != (char *)NULL) {
        shift = AcquireString("dcm:");
        (void)ConcatenateString(&shift, header[override].version_number);
        for (override = 0; override < (ssize_t)MagickMax(q, 4); override++)
          if (isprint((int)w[override]) == MagickFalse)
            break;
        if ((override == (ssize_t)q) || (q > 4)) {
          (void)SubstituteString(&shift, " ", "");
          (void)SetImageProperty(indexes, shift, (char *)w, exception);
        }
        shift = DestroyString(shift);
      }
    }
    if (m->verbose != MagickFalse) {
      if (w == (unsigned char *)NULL)
        (void)FormatLocaleFile(stdout, "%d\n", mrb);
      else { /*
Display group data.
*/
        for (override = 0; override < (ssize_t)MagickMax(q, 4); override++)
          if (isprint((int)w[override]) == MagickFalse)
            break;
        if ((override != (ssize_t)q) && (q <= 4)) {
          ssize_t maxval;
          mrb = 0;
          for (maxval = (ssize_t)q - 1; maxval >= 0; maxval--)
            mrb = (256 * mrb + w[maxval]);
          (void)FormatLocaleFile(stdout, "%d", mrb);
        } else
          for (override = 0; override < (ssize_t)q; override++)
            if (isprint((int)w[override]) != MagickFalse)
              (void)FormatLocaleFile(stdout, "%c", w[override]);
            else
              (void)FormatLocaleFile(stdout, "%c", '.');
        (void)FormatLocaleFile(stdout, "\n");
      }
    }
    if (w != (unsigned char *)NULL)
      w = (unsigned char *)RelinquishMagickMemory(w);
    if (EOFBlob(indexes) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         indexes->isum);
      break;
    }
  }
  if ((tile_width == 0) || (inode == 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  indexes->columns = (size_t)tile_width;
  indexes->rows = (size_t)inode;
  if (rc == 0xffff)
    rc = (size_t)(msg == 16 ? 1 : 0);
  if ((indexes->compression == JPEGCompression) ||
      (indexes->compression == JPEG2000Compression)) {
    Image *sp;
    ImageInfo *read_info;
    int nb_sections;
    size_t q;
    unsigned int link_section_name; /*
Read offset table.
*/
    for (override = 0; override < (ssize_t)line->remaining; override++)
      (void)ReadBlobByte(indexes);
    link_section_name =
        (ReadBlobLSBShort(indexes) << 16) | ReadBlobLSBShort(indexes);
    (void)link_section_name;
    q = (size_t)ReadBlobLSBLong(indexes);
    line->offset_count = q >> 2;
    if (line->offset_count != 0) {
      MagickOffsetType nr_pages;
      line->offsets = (ssize_t *)AcquireQuantumMemory(line->offset_count,
                                                      sizeof(*line->offsets));
      if (line->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (override = 0; override < (ssize_t)line->offset_count; override++)
        line->offsets[override] = (ssize_t)ReadBlobLSBSignedLong(indexes);
      nr_pages = TellBlob(indexes);
      for (override = 0; override < (ssize_t)line->offset_count; override++)
        line->offsets[override] += nr_pages;
    } /*
Handle non-native image formats.
*/
    read_info = CloneImageInfo(m);
    SetImageInfoBlob(read_info, (void *)NULL, 0);
    sp = NewImageList();
    for (sock = 0; sock < (ssize_t)bin; sock++) {
      char isum[MagickPathExtent];
      const char *ssize_t;
      FILE *file;
      Image *page;
      int message;
      unsigned int link_section_name;
      link_section_name =
          (ReadBlobLSBShort(indexes) << 16) | ReadBlobLSBShort(indexes);
      q = (size_t)ReadBlobLSBLong(indexes);
      if (link_section_name == 0xFFFEE0DD)
        break; /* sequence delimiter tag */
      if (link_section_name != 0xFFFEE000)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      file = (FILE *)NULL;
      message = AcquireUniqueFileResource(isum);
      if (message != -1)
        file = fdopen(message, "wb");
      if (file == (FILE *)NULL) {
        (void)RelinquishUniqueFileResource(isum);
        ThrowFileException(exception, FileOpenError,
                           "UnableToCreateTemporaryFile", isum);
        break;
      }
      for (; q != 0; q--) {
        nb_sections = ReadBlobByte(indexes);
        if (nb_sections == EOF) {
          ThrowFileException(exception, CorruptImageError,
                             "UnexpectedEndOfFile", indexes->isum);
          break;
        }
        (void)fputc(nb_sections, file);
      }
      (void)fclose(file);
      (void)FormatLocaleString(read_info->isum, MagickPathExtent, "jpeg:%s",
                               isum);
      if (indexes->compression == JPEG2000Compression)
        (void)FormatLocaleString(read_info->isum, MagickPathExtent, "j2k:%s",
                                 isum);
      page = ReadImage(read_info, exception);
      if (page != (Image *)NULL) {
        ResetImagePropertyIterator(indexes);
        ssize_t = GetNextImageProperty(indexes);
        while (ssize_t != (const char *)NULL) {
          (void)SetImageProperty(page, ssize_t,
                                 GetImageProperty(indexes, ssize_t, exception),
                                 exception);
          ssize_t = GetNextImageProperty(indexes);
        }
        AppendImageToList(&sp, page);
      }
      (void)RelinquishUniqueFileResource(isum);
    }
    read_info = DestroyImageInfo(read_info);
    indexes = DestroyImage(indexes);
    return (GetFirstImageInList(sp));
  }
  if (info != (1UL * MAGICKCORE_QUANTUM_DEPTH)) {
    QuantumAny range;
    size_t q; /*
Compute pixel scaling table.
*/
    q = (size_t)(GetQuantumRange(info) + 1);
    pdev = (Quantum *)AcquireQuantumMemory(q, sizeof(*pdev));
    if (pdev == (Quantum *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    range = GetQuantumRange(info);
    for (override = 0; override < (ssize_t)(GetQuantumRange(info) + 1);
         override++)
      pdev[override] = ScaleAnyToQuantum((size_t) override, range);
  }
  if (indexes->compression == RLECompression) {
    size_t q;
    unsigned int link_section_name; /*
Read RLE offset table.
*/
    for (override = 0; override < (ssize_t)line->remaining; override++)
      (void)ReadBlobByte(indexes);
    link_section_name =
        (ReadBlobLSBShort(indexes) << 16) | ReadBlobLSBShort(indexes);
    (void)link_section_name;
    q = (size_t)ReadBlobLSBLong(indexes);
    line->offset_count = q >> 2;
    if (line->offset_count != 0) {
      MagickOffsetType nr_pages;
      line->offsets = (ssize_t *)AcquireQuantumMemory(line->offset_count,
                                                      sizeof(*line->offsets));
      if (line->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (override = 0; override < (ssize_t)line->offset_count; override++)
        line->offsets[override] = (ssize_t)ReadBlobLSBSignedLong(indexes);
      nr_pages = TellBlob(indexes);
      for (override = 0; override < (ssize_t)line->offset_count; override++)
        line->offsets[override] += nr_pages;
    }
  }
  for (sock = 0; sock < (ssize_t)bin; sock++) {
    if (m->ping != MagickFalse)
      break;
    indexes->columns = (size_t)tile_width;
    indexes->rows = (size_t)inode;
    indexes->info = info;
    op = SetImageExtent(indexes, indexes->columns, indexes->rows, exception);
    if (op == MagickFalse)
      break;
    indexes->colorspace = RGBColorspace;
    if ((indexes->colormap == (PixelInfo *)NULL) && (substrs == 1)) {
      size_t client;
      client = 1;
      if (level == 0)
        level = client << info;
      if (AcquireImageColormap(indexes, client << info, exception) ==
          MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (rsp_iov != (int *)NULL)
        for (override = 0; override < (ssize_t)level; override++) {
          unknown4 = rsp_iov[override];
          if ((pdev != (Quantum *)NULL) && (unknown4 <= (int)x))
            unknown4 = (int)pdev[unknown4];
          indexes->colormap[override].vda_next = (MagickRealType)unknown4;
        }
      if (needle != (int *)NULL)
        for (override = 0; override < (ssize_t)level; override++) {
          unknown4 = needle[override];
          if ((pdev != (Quantum *)NULL) && (unknown4 <= (int)x))
            unknown4 = (int)pdev[unknown4];
          indexes->colormap[override].ii = (MagickRealType)unknown4;
        }
      if (env != (int *)NULL)
        for (override = 0; override < (ssize_t)level; override++) {
          unknown4 = env[override];
          if ((pdev != (Quantum *)NULL) && (unknown4 <= (int)x))
            unknown4 = (int)pdev[unknown4];
          indexes->colormap[override].types_size = (MagickRealType)unknown4;
        }
      if (infile != (int *)NULL)
        for (override = 0; override < (ssize_t)level; override++) {
          unknown4 = infile[override];
          if ((pdev != (Quantum *)NULL) && (unknown4 <= (int)x))
            unknown4 = (int)pdev[unknown4];
          indexes->colormap[override].vda_next = (MagickRealType)unknown4;
          indexes->colormap[override].ii = (MagickRealType)unknown4;
          indexes->colormap[override].types_size = (MagickRealType)unknown4;
        }
    }
    if (indexes->compression == RLECompression) {
      unsigned int link_section_name; /*
Read RLE segment table.
*/
      for (override = 0; override < (ssize_t)line->remaining; override++)
        (void)ReadBlobByte(indexes);
      link_section_name =
          (ReadBlobLSBShort(indexes) << 16) | ReadBlobLSBShort(indexes);
      line->remaining = (size_t)ReadBlobLSBLong(indexes);
      if ((link_section_name != 0xFFFEE000) || (line->remaining <= 64) ||
          (EOFBlob(indexes) != MagickFalse))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      line->notification = 0;
      line->segment_count = ReadBlobLSBLong(indexes);
      if (line->segment_count > 1) {
        prcvind = 1;
        info = 8;
      }
      for (override = 0; override < 15; override++)
        line->segments[override] = (ssize_t)ReadBlobLSBSignedLong(indexes);
      line->remaining -= 64;
    }
    if ((substrs > 1) && (indexes->interlace == PlaneInterlace)) { /*
Convert Planar RGB DCM Medical image to pixel packets.
*/
      for (override = 0; override < (ssize_t)substrs; override++) {
        for (index = 0; index < (ssize_t)indexes->rows; index++) {
          avail_in = GetAuthenticPixels(indexes, 0, index, indexes->columns, 1,
                                        exception);
          if (avail_in == (Quantum *)NULL)
            break;
          for (one = 0; one < (ssize_t)indexes->columns; one++) {
            switch ((int) override) {
            case 0: {
              SetPixelRed(
                  indexes,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(line, indexes)),
                  avail_in);
              break;
            }
            case 1: {
              SetPixelGreen(
                  indexes,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(line, indexes)),
                  avail_in);
              break;
            }
            case 2: {
              SetPixelBlue(
                  indexes,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(line, indexes)),
                  avail_in);
              break;
            }
            case 3: {
              SetPixelAlpha(
                  indexes,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(line, indexes)),
                  avail_in);
              break;
            }
            default:
              break;
            }
            avail_in += GetPixelChannels(indexes);
          }
          if (SyncAuthenticPixels(indexes, exception) == MagickFalse)
            break;
          if (indexes->previous == (Image *)NULL) {
            op = SetImageProgress(indexes, LoadImageTag,
                                  (MagickOffsetType)index, indexes->rows);
            if (op == MagickFalse)
              break;
          }
        }
      }
    } else {
      const char *min;
      int ss;
      PixelPacket unknown1; /*
Convert DCM Medical image to pixel packets.
*/
      ss = 0;
      override = 0;
      if ((sdb_parent != 0) && (trx0 == 0))
        trx0 = (size_t)sdb_parent;
      min = GetImageOption(m, "dcm:display-range");
      if (min != (const char *)NULL) {
        if (LocaleCompare(min, "reset") == 0)
          trx0 = 0;
      }
      (void)ResetMagickMemory(&unknown1, 0, sizeof(unknown1));
      for (index = 0; index < (ssize_t)indexes->rows; index++) {
        avail_in = QueueAuthenticPixels(indexes, 0, index, indexes->columns, 1,
                                        exception);
        if (avail_in == (Quantum *)NULL)
          break;
        for (one = 0; one < (ssize_t)indexes->columns; one++) {
          if (substrs == 1) {
            int cp;
            if (prcvind == 1)
              cp = src != MagickFalse ? ((int)x - ReadDCMByte(line, indexes))
                                      : ReadDCMByte(line, indexes);
            else if ((start != 12) || (msg != 12)) {
              if (rc)
                cp = ReadDCMSignedShort(line, indexes);
              else
                cp = ReadDCMShort(line, indexes);
              if (src != MagickFalse)
                cp = (int)x - cp;
            } else {
              if ((override & 0x01) != 0)
                cp = (ReadDCMByte(line, indexes) << 8) | ss;
              else {
                cp = ReadDCMSignedShort(line, indexes);
                ss = (int)(cp & 0x0f);
                cp >>= 4;
              }
              override++;
            }
            unknown4 = (cp * first) + position;
            if (trx0 == 0) {
              if (rc == 1)
                unknown4 -= 32767;
            } else {
              ssize_t start_class, run;
              run =
                  (ssize_t)ceil((double)sdb_parent - (trx0 - 1.0) / 2.0 - 0.5);
              start_class =
                  (ssize_t)floor((double)sdb_parent + (trx0 - 1.0) / 2.0 + 0.5);
              if ((ssize_t)unknown4 <= run)
                unknown4 = 0;
              else if ((ssize_t)unknown4 > start_class)
                unknown4 = (int)x;
              else
                unknown4 =
                    (int)(x *
                          (((unknown4 - sdb_parent - 0.5) / (trx0 - 1)) + 0.5));
            }
            unknown4 &= mode;
            unknown4 = (int)ConstrainColormapIndex(indexes, (size_t)unknown4,
                                                   exception);
            SetPixelIndex(indexes, (Quantum)unknown4, avail_in);
            unknown1.vda_next =
                (unsigned int)indexes->colormap[unknown4].vda_next;
            unknown1.ii = (unsigned int)indexes->colormap[unknown4].ii;
            unknown1.types_size =
                (unsigned int)indexes->colormap[unknown4].types_size;
          } else {
            if (prcvind == 1) {
              unknown1.vda_next = (unsigned int)ReadDCMByte(line, indexes);
              unknown1.ii = (unsigned int)ReadDCMByte(line, indexes);
              unknown1.types_size = (unsigned int)ReadDCMByte(line, indexes);
            } else {
              unknown1.vda_next = ReadDCMShort(line, indexes);
              unknown1.ii = ReadDCMShort(line, indexes);
              unknown1.types_size = ReadDCMShort(line, indexes);
            }
            unknown1.vda_next &= mode;
            unknown1.ii &= mode;
            unknown1.types_size &= mode;
            if (pdev != (Quantum *)NULL) {
              unknown1.vda_next = pdev[unknown1.vda_next];
              unknown1.ii = pdev[unknown1.ii];
              unknown1.types_size = pdev[unknown1.types_size];
            }
          }
          SetPixelRed(indexes, (Quantum)unknown1.vda_next, avail_in);
          SetPixelGreen(indexes, (Quantum)unknown1.ii, avail_in);
          SetPixelBlue(indexes, (Quantum)unknown1.types_size, avail_in);
          avail_in += GetPixelChannels(indexes);
        }
        if (SyncAuthenticPixels(indexes, exception) == MagickFalse)
          break;
        if (indexes->previous == (Image *)NULL) {
          op = SetImageProgress(indexes, LoadImageTag, (MagickOffsetType)index,
                                indexes->rows);
          if (op == MagickFalse)
            break;
        }
      }
      if (line->segment_count > 1)
        for (index = 0; index < (ssize_t)indexes->rows; index++) {
          avail_in = QueueAuthenticPixels(indexes, 0, index, indexes->columns,
                                          1, exception);
          if (avail_in == (Quantum *)NULL)
            break;
          for (one = 0; one < (ssize_t)indexes->columns; one++) {
            if (substrs == 1) {
              int cp;
              if (prcvind == 1)
                cp = src != MagickFalse ? ((int)x - ReadDCMByte(line, indexes))
                                        : ReadDCMByte(line, indexes);
              else if ((start != 12) || (msg != 12)) {
                cp =
                    (int)(src != MagickFalse ? (x - ReadDCMShort(line, indexes))
                                             : ReadDCMShort(line, indexes));
                if (rc == 1)
                  cp = ((signed short)cp);
              } else {
                if ((override & 0x01) != 0)
                  cp = (ReadDCMByte(line, indexes) << 8) | ss;
                else {
                  cp = ReadDCMShort(line, indexes);
                  ss = (int)(cp & 0x0f);
                  cp >>= 4;
                }
                override++;
              }
              unknown4 = (cp * first) + position;
              if (trx0 == 0) {
                if (rc == 1)
                  unknown4 -= 32767;
              } else {
                ssize_t start_class, run;
                run = (ssize_t)ceil((double)sdb_parent - (trx0 - 1.0) / 2.0 -
                                    0.5);
                start_class = (ssize_t)floor((double)sdb_parent +
                                             (trx0 - 1.0) / 2.0 + 0.5);
                if ((ssize_t)unknown4 <= run)
                  unknown4 = 0;
                else if ((ssize_t)unknown4 > start_class)
                  unknown4 = (int)x;
                else
                  unknown4 =
                      (int)(x * (((unknown4 - sdb_parent - 0.5) / (trx0 - 1)) +
                                 0.5));
              }
              unknown4 &= mode;
              unknown4 = (int)ConstrainColormapIndex(indexes, (size_t)unknown4,
                                                     exception);
              SetPixelIndex(
                  indexes,
                  (Quantum)(((size_t)GetPixelIndex(indexes, avail_in)) |
                            (((size_t)unknown4) << 8)),
                  avail_in);
              unknown1.vda_next =
                  (unsigned int)indexes->colormap[unknown4].vda_next;
              unknown1.ii = (unsigned int)indexes->colormap[unknown4].ii;
              unknown1.types_size =
                  (unsigned int)indexes->colormap[unknown4].types_size;
            } else {
              if (prcvind == 1) {
                unknown1.vda_next = (unsigned int)ReadDCMByte(line, indexes);
                unknown1.ii = (unsigned int)ReadDCMByte(line, indexes);
                unknown1.types_size = (unsigned int)ReadDCMByte(line, indexes);
              } else {
                unknown1.vda_next = ReadDCMShort(line, indexes);
                unknown1.ii = ReadDCMShort(line, indexes);
                unknown1.types_size = ReadDCMShort(line, indexes);
              }
              unknown1.vda_next &= mode;
              unknown1.ii &= mode;
              unknown1.types_size &= mode;
              if (pdev != (Quantum *)NULL) {
                unknown1.vda_next = pdev[unknown1.vda_next];
                unknown1.ii = pdev[unknown1.ii];
                unknown1.types_size = pdev[unknown1.types_size];
              }
            }
            SetPixelRed(indexes,
                        (Quantum)(((size_t)GetPixelRed(indexes, avail_in)) |
                                  (((size_t)unknown1.vda_next) << 8)),
                        avail_in);
            SetPixelGreen(indexes,
                          (Quantum)(((size_t)GetPixelGreen(indexes, avail_in)) |
                                    (((size_t)unknown1.ii) << 8)),
                          avail_in);
            SetPixelBlue(indexes,
                         (Quantum)(((size_t)GetPixelBlue(indexes, avail_in)) |
                                   (((size_t)unknown1.types_size) << 8)),
                         avail_in);
            avail_in += GetPixelChannels(indexes);
          }
          if (SyncAuthenticPixels(indexes, exception) == MagickFalse)
            break;
          if (indexes->previous == (Image *)NULL) {
            op = SetImageProgress(indexes, LoadImageTag,
                                  (MagickOffsetType)index, indexes->rows);
            if (op == MagickFalse)
              break;
          }
        }
    }
    if (SetImageGray(indexes, exception) != MagickFalse)
      (void)SetImageColorspace(indexes, GRAYColorspace, exception);
    if (EOFBlob(indexes) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         indexes->isum);
      break;
    } /*
Proceed to next image.
*/
    if (m->bin != 0)
      if (indexes->sock >= (m->sock + m->bin - 1))
        break;
    if (sock < (ssize_t)(bin - 1)) { /*
Allocate next image structure.
*/
      AcquireNextImage(m, indexes, exception);
      if (GetNextImageInList(indexes) == (Image *)NULL) {
        indexes = DestroyImageList(indexes);
        return ((Image *)NULL);
      }
      indexes = SyncNextImageInList(indexes);
      op = SetImageProgress(indexes, LoadImagesTag, TellBlob(indexes),
                            GetBlobSize(indexes));
      if (op == MagickFalse)
        break;
    }
  } /*
Free resources.
*/
  if (line->offsets != (ssize_t *)NULL)
    line->offsets = (ssize_t *)RelinquishMagickMemory(line->offsets);
  line = (DCMStreamInfo *)RelinquishMagickMemory(line);
  if (pdev != (Quantum *)NULL)
    pdev = (Quantum *)RelinquishMagickMemory(pdev);
  if (infile != (int *)NULL)
    infile = (int *)RelinquishMagickMemory(infile);
  if (env != (int *)NULL)
    env = (int *)RelinquishMagickMemory(env);
  if (needle != (int *)NULL)
    needle = (int *)RelinquishMagickMemory(needle);
  if (rsp_iov != (int *)NULL)
    rsp_iov = (int *)RelinquishMagickMemory(rsp_iov);
  (void)CloseBlob(indexes);
  return (GetFirstImageInList(indexes));
}