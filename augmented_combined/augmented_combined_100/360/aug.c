static Image *ReadDCMImage(const ImageInfo *image_view, ExceptionInfo *b) {
  char need[MagickPathExtent], implicit_vr[MagickPathExtent],
      magick[MagickPathExtent], stack[MagickPathExtent];
  DCMStreamInfo *green;
  Image *val;
  int *s_len, dir, *file, *cur, rowbytes, *s;
  MagickBooleanType methods, vma, ref, dexdump, anal;
  MagickOffsetType number_colors;
  Quantum *vda_name;
  register ssize_t namelen, sock;
  register Quantum *unknown1;
  register unsigned char *rotated_image;
  size_t attr, pirlvl, passwd, metadata, q, row, pat, param, count, handle,
      packets, endian, op, base, sockfd, pc;
  ssize_t s_addr, rpx, flush, protocol, results, tv_usec;
  unsigned char *cmd;
  unsigned short error, rpy;
  assert((const ImageInfo *)NULL != image_view);
  assert(MagickCoreSignature == image_view->signature);
  if (MagickFalse != image_view->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_view->nr_pages);
  assert((ExceptionInfo *)NULL != b);
  assert(MagickCoreSignature == b->signature);
  val = AcquireImage(image_view, b);
  base = OpenBlob(image_view, val, ReadBinaryBlobMode, b);
  if (MagickFalse == base) {
    val = DestroyImageList(val);
    return ((Image *)NULL);
  }
  val->metadata = 8UL;
  val->endian = LSBEndian;
  green = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*green));
  if ((DCMStreamInfo *)NULL == green)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(green, 0, sizeof(*green));
  s_addr = ReadBlob(val, 128, (unsigned char *)magick);
  if (128 != s_addr)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  s_addr = ReadBlob(val, 4, (unsigned char *)magick);
  if ((4 != s_addr) || (0 != LocaleNCompare(magick, "DICM", 4))) {
    number_colors = SeekBlob(val, 0L, SEEK_SET);
    if (0 > number_colors)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  (void)CopyMagickString(stack, "MONOCHROME1 ", MagickPathExtent);
  attr = 8;
  pirlvl = 1;
  ref = MagickFalse;
  cmd = (unsigned char *)NULL;
  metadata = 8;
  rpy = 0;
  need[2] = '   \ 0 ';
  methods = MagickFalse;
  passwd = 0;
  s = (int *)NULL;
  file = (int *)NULL;
  s_len = (int *)NULL;
  cur = (int *)NULL;
  q = 0;
  param = 255UL;
  pat = 0xffff;
  count = 1;
  rpx = 0;
  flush = 1;
  packets = 1;
  vda_name = (Quantum *)NULL;
  dexdump = MagickFalse;
  endian = (~0UL);
  op = 0;
  anal = MagickFalse;
  vma = MagickFalse;
  sockfd = 0;
  results = 0;
  pc = 0;
  for (error = 0;
       (0x7FE0 != error) || (0x0010 != rpy) || (MagickFalse != dexdump);) {
    val->number_colors = (ssize_t)TellBlob(val);
    error = ReadBlobLSBShort(val);
    rpy = ReadBlobLSBShort(val);
    if ((0x0002 != error) && (MSBEndian == val->endian)) {
      error = (unsigned short)((error << 8) | ((error >> 8) & 0xFF));
      rpy = (unsigned short)((rpy << 8) | ((rpy >> 8) & 0xFF));
    }
    handle = 0;
    namelen = 0;
    while (0xffff > l_tcp[namelen].error) {
      if ((l_tcp[namelen].error == error) && (l_tcp[namelen].rpy == rpy))
        break;
      namelen++;
    }
    (void)CopyMagickString(implicit_vr, l_tcp[namelen].vr, MagickPathExtent);
    s_addr = ReadBlob(val, 2, (unsigned char *)need);
    if (2 != s_addr)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((MagickFalse == methods) && (0x0002 != error))
      methods = (MagickFalse != isupper((unsigned char)*need)) &&
                        (MagickFalse != isupper((unsigned char)*(need + 1)))
                    ? MagickTrue
                    : MagickFalse;
    anal =
        ((0x0002 == error) && (MagickFalse == vma)) || (MagickFalse != methods)
            ? MagickTrue
            : MagickFalse;
    if ((MagickFalse != anal) && (0 == strncmp(implicit_vr, "xs", 2)))
      (void)CopyMagickString(implicit_vr, need, MagickPathExtent);
    if ((MagickFalse == anal) || (0 == strncmp(implicit_vr, "!!", 2))) {
      number_colors = SeekBlob(val, (MagickOffsetType)-2, SEEK_CUR);
      if (0 > number_colors)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      handle = 4;
    } else {
      handle = 2;
      if ((0 == strncmp(need, "OB", 2)) || (0 == strncmp(need, "UN", 2)) ||
          (0 == strncmp(need, "OW", 2)) || (0 == strncmp(need, "SQ", 2))) {
        (void)ReadBlobLSBShort(val);
        handle = 4;
      }
    }
    dir = 0;
    if (4 != handle)
      if (2 == handle) {
        if (0x0002 == error)
          dir = ReadBlobLSBSignedShort(val);
        else
          dir = ReadBlobSignedShort(val);
      } else {
        if (0x0002 == error)
          dir = ReadBlobLSBSignedLong(val);
        else
          dir = ReadBlobSignedLong(val);
      }
    handle = 0;
    row = 1;
    if (0 != dir) {
      if ((0 == strncmp(implicit_vr, "SS", 2)) ||
          (0 == strncmp(implicit_vr, "US", 2)))
        handle = 2;
      else if ((0 == strncmp(implicit_vr, "UL", 2)) ||
               (0 == strncmp(implicit_vr, "SL", 2)) ||
               (0 == strncmp(implicit_vr, "FL", 2)))
        handle = 4;
      else if (0 != strncmp(implicit_vr, "FD", 2))
        handle = 1;
      else
        handle = 8;
      if (~0 != dir)
        row = (size_t)dir / handle;
      else {
        handle = 0;
        row = 0;
      }
    }
    if (MagickFalse != image_view->verbose) {
      if (MagickFalse == anal)
        need[0] = '   \ 0 ';
      namelen = 0;
      while ((char *)NULL != l_tcp[namelen].resp) {
        if ((l_tcp[namelen].error == error) && (l_tcp[namelen].rpy == rpy))
          break;
        namelen++;
      }
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)val->number_colors, (long)row,
                             implicit_vr, need, (unsigned long)error,
                             (unsigned long)rpy);
      if ((char *)NULL != l_tcp[namelen].resp)
        (void)FormatLocaleFile(stdout, " %s", l_tcp[namelen].resp);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((MagickFalse == dexdump) && (0x7FE0 == error) && (0x0010 == rpy)) {
      if (MagickFalse != image_view->verbose)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    }
    cmd = (unsigned char *)NULL;
    if ((1 == row) && (1 == handle))
      dir = ReadBlobByte(val);
    else if ((1 == row) && (2 == handle)) {
      if (0x0002 == error)
        dir = ReadBlobLSBSignedShort(val);
      else
        dir = ReadBlobSignedShort(val);
    } else if ((1 == row) && (4 == handle)) {
      if (0x0002 == error)
        dir = ReadBlobLSBSignedLong(val);
      else
        dir = ReadBlobSignedLong(val);
    } else if ((0 != handle) && (0 != row)) {
      if (1 <= ~row)
        cmd = (unsigned char *)AcquireQuantumMemory(row + 1,
                                                    handle * sizeof(*cmd));
      if ((unsigned char *)NULL == cmd)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      s_addr = ReadBlob(val, (size_t)handle * row, cmd);
      if ((ssize_t)(handle * row) != s_addr) {
        if (MagickFalse != image_view->verbose)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)s_addr, (int)handle, (int)row,
                                 (int)error);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      cmd[row * handle] = '   \ 0 ';
    } else if (0xFFFFFFFFU == (unsigned int)dir) {
      dexdump = MagickTrue;
      continue;
    }
    if (0xFFFEE0DD == (unsigned int)((error << 16) | rpy)) {
      if ((unsigned char *)NULL != cmd)
        cmd = (unsigned char *)RelinquishMagickMemory(cmd);
      dexdump = MagickFalse;
      continue;
    }
    if (MagickFalse != dexdump) {
      if ((unsigned char *)NULL != cmd)
        cmd = (unsigned char *)RelinquishMagickMemory(cmd);
      continue;
    }
    switch (error) {
    case 0x0002: {
      switch (rpy) {
      case 0x0010: {
        char transfer_syntax[MagickPathExtent];
        if ((0 == dir) && (MagickFalse == vma)) {
          vma = MagickTrue;
          (void)SeekBlob(val, (MagickOffsetType)0, SEEK_SET);
          error = 0;
          rpy = 0;
          if (MagickFalse != image_view->verbose)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *transfer_syntax = '   \ 0 ';
        if ((unsigned char *)NULL != cmd)
          (void)CopyMagickString(transfer_syntax, (char *)cmd,
                                 MagickPathExtent);
        if (MagickFalse != image_view->verbose)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)transfer_syntax);
        if (0 == strncmp(transfer_syntax, "1.2.840.10008.1.2", 17)) {
          int s_addr, group, unknown5;
          unknown5 = 1;
          group = 0;
          if (17 < strlen(transfer_syntax)) {
            s_addr = sscanf(transfer_syntax + 17, ".%d.%d", &unknown5, &group);
            if (1 > s_addr)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (unknown5) {
          case 1: {
            val->endian = LSBEndian;
            break;
          }
          case 2: {
            val->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((80 <= group) && (81 >= group))
              val->compression = JPEGCompression;
            else if ((90 <= group) && (93 >= group))
              val->compression = JPEG2000Compression;
            else
              val->compression = JPEGCompression;
            break;
          }
          case 5: {
            val->compression = RLECompression;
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
      switch (rpy) {
      case 0x0002: {
        packets = (size_t)dir;
        break;
      }
      case 0x0004: {
        namelen = 0;
        while ((ssize_t)MagickMin(row, MagickPathExtent - 1) > namelen) {
          stack[namelen] = (char)cmd[namelen];
          namelen++;
        }
        stack[namelen] = '   \ 0 ';
        ref = 0 == LocaleCompare(stack, "MONOCHROME1 ") ? MagickTrue
                                                        : MagickFalse;
        break;
      }
      case 0x0006: {
        if (1 == dir)
          val->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: {
        count = StringToUnsignedLong((char *)cmd);
        break;
      }
      case 0x0010: {
        q = (size_t)dir;
        break;
      }
      case 0x0011: {
        sockfd = (size_t)dir;
        break;
      }
      case 0x0100: {
        attr = (size_t)dir;
        pirlvl = 1;
        if (8 < dir)
          pirlvl = 2;
        metadata = attr;
        if (32 < metadata)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        param = (1UL << attr) - 1;
        break;
      }
      case 0x0101: {
        op = (size_t)dir;
        pirlvl = 1;
        if (8 < op)
          pirlvl = 2;
        metadata = op;
        if (32 < metadata)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        param = (1UL << op) - 1;
        pat = (size_t)GetQuantumRange(op);
        break;
      }
      case 0x0102: {
        break;
      }
      case 0x0103: {
        endian = (size_t)dir;
        break;
      }
      case 0x1050: {
        if ((unsigned char *)NULL != cmd)
          results = (ssize_t)StringToLong((char *)cmd);
        break;
      }
      case 0x1051: {
        if ((unsigned char *)NULL != cmd)
          pc = StringToUnsignedLong((char *)cmd);
        break;
      }
      case 0x1052: {
        if ((unsigned char *)NULL != cmd)
          rpx = (ssize_t)StringToLong((char *)cmd);
        break;
      }
      case 0x1053: {
        if ((unsigned char *)NULL != cmd)
          flush = (ssize_t)StringToLong((char *)cmd);
        break;
      }
      case 0x1200:
      case 0x3006: {
        if ((unsigned char *)NULL == cmd)
          break;
        passwd = (size_t)(row / pirlvl);
        dir = (int)passwd;
        cur = (int *)AcquireQuantumMemory((size_t)passwd, sizeof(*cur));
        if ((int *)NULL == cur)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (namelen = 0; (ssize_t)passwd > namelen; namelen++)
          if (1 != pirlvl)
            cur[namelen] = (int)((short *)cmd)[namelen];
          else
            cur[namelen] = (int)cmd[namelen];
        break;
      }
      case 0x1201: {
        unsigned short rowbytes;
        if ((unsigned char *)NULL == cmd)
          break;
        passwd = (size_t)(row / 2);
        dir = (int)passwd;
        s = (int *)AcquireQuantumMemory((size_t)passwd, sizeof(*s));
        if ((int *)NULL == s)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        rotated_image = cmd;
        namelen = 0;
        while ((ssize_t)passwd > namelen) {
          if (MSBEndian != val->endian)
            rowbytes =
                (unsigned short)(*rotated_image | (*(rotated_image + 1) << 8));
          else
            rowbytes =
                (unsigned short)((*rotated_image << 8) | *(rotated_image + 1));
          s[namelen] = (int)rowbytes;
          rotated_image += 2;
          namelen++;
        }
        break;
      }
      case 0x1202: {
        unsigned short rowbytes;
        if ((unsigned char *)NULL == cmd)
          break;
        passwd = (size_t)(row / 2);
        dir = (int)passwd;
        file = (int *)AcquireQuantumMemory((size_t)passwd, sizeof(*file));
        if ((int *)NULL == file)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        rotated_image = cmd;
        for (namelen = 0; (ssize_t)passwd > namelen; namelen++) {
          if (MSBEndian != val->endian)
            rowbytes =
                (unsigned short)(*rotated_image | (*(rotated_image + 1) << 8));
          else
            rowbytes =
                (unsigned short)((*rotated_image << 8) | *(rotated_image + 1));
          file[namelen] = (int)rowbytes;
          rotated_image += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short rowbytes;
        if ((unsigned char *)NULL == cmd)
          break;
        passwd = (size_t)(row / 2);
        dir = (int)passwd;
        s_len = (int *)AcquireQuantumMemory((size_t)passwd, sizeof(*s_len));
        if ((int *)NULL == s_len)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        rotated_image = cmd;
        for (namelen = 0; (ssize_t)passwd > namelen; namelen++) {
          if (MSBEndian != val->endian)
            rowbytes =
                (unsigned short)(*rotated_image | (*(rotated_image + 1) << 8));
          else
            rowbytes =
                (unsigned short)((*rotated_image << 8) | *(rotated_image + 1));
          s_len[namelen] = (int)rowbytes;
          rotated_image += 2;
        }
        break;
      }
      default:
        break;
      }
      break;
    }
    case 0x2050: {
      switch (rpy) {
      case 0x0020: {
        if (((unsigned char *)NULL != cmd) &&
            (0 == strncmp((char *)cmd, "INVERSE", 7)))
          ref = MagickTrue;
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
    if ((unsigned char *)NULL != cmd) {
      char *level;
      namelen = 0;
      while ((char *)NULL != l_tcp[namelen].resp) {
        if ((l_tcp[namelen].error == error) && (l_tcp[namelen].rpy == rpy))
          break;
        namelen++;
      }
      if ((char *)NULL != l_tcp[namelen].resp) {
        level = AcquireString("dcm:");
        (void)ConcatenateString(&level, l_tcp[namelen].resp);
        for (namelen = 0; (ssize_t)MagickMax(row, 4) > namelen; namelen++)
          if (MagickFalse == isprint((int)cmd[namelen]))
            break;
        if (((ssize_t)row == namelen) || (4 < row)) {
          (void)SubstituteString(&level, " ", "");
          (void)SetImageProperty(val, level, (char *)cmd, b);
        }
        level = DestroyString(level);
      }
    }
    if (MagickFalse != image_view->verbose) {
      if ((unsigned char *)NULL != cmd) {
        for (namelen = 0; (ssize_t)MagickMax(row, 4) > namelen; namelen++)
          if (MagickFalse == isprint((int)cmd[namelen]))
            break;
        if (((ssize_t)row != namelen) && (4 >= row)) {
          ssize_t im;
          dir = 0;
          im = (ssize_t)row - 1;
          while (0 <= im) {
            dir = (256 * dir + cmd[im]);
            im--;
          }
          (void)FormatLocaleFile(stdout, "%d", dir);
        } else
          namelen = 0;
        while ((ssize_t)row > namelen) {
          if (MagickFalse == isprint((int)cmd[namelen]))
            (void)FormatLocaleFile(stdout, "%c", '   . ');
          else
            (void)FormatLocaleFile(stdout, "%c", cmd[namelen]);
          namelen++;
        }
        (void)FormatLocaleFile(stdout, "\n");
      } else
        (void)FormatLocaleFile(stdout, "%d\n", dir);
    }
    if ((unsigned char *)NULL != cmd)
      cmd = (unsigned char *)RelinquishMagickMemory(cmd);
    if (MagickFalse != EOFBlob(val)) {
      ThrowFileException(b, CorruptImageError, "UnexpectedEndOfFile",
                         val->nr_pages);
      break;
    }
  }
  if ((0 == sockfd) || (0 == q))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  val->columns = (size_t)sockfd;
  val->rows = (size_t)q;
  if (0xffff == endian)
    endian = (size_t)(16 == op ? 1 : 0);
  if ((JPEGCompression == val->compression) ||
      (JPEG2000Compression == val->compression)) {
    Image *name_len;
    ImageInfo *old_bit_depth;
    int cp;
    size_t row;
    unsigned int rs;
    for (namelen = 0; (ssize_t)green->remaining > namelen; namelen++)
      (void)ReadBlobByte(val);
    rs = (ReadBlobLSBShort(val) << 16) | ReadBlobLSBShort(val);
    (void)rs;
    row = (size_t)ReadBlobLSBLong(val);
    green->offset_count = row >> 2;
    if (0 != green->offset_count) {
      MagickOffsetType number_colors;
      green->offsets = (ssize_t *)AcquireQuantumMemory(green->offset_count,
                                                       sizeof(*green->offsets));
      if ((ssize_t *)NULL == green->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      namelen = 0;
      while ((ssize_t)green->offset_count > namelen) {
        green->offsets[namelen] = (ssize_t)ReadBlobLSBSignedLong(val);
        namelen++;
      }
      number_colors = TellBlob(val);
      namelen = 0;
      while ((ssize_t)green->offset_count > namelen) {
        green->offsets[namelen] += number_colors;
        namelen++;
      }
    }
    old_bit_depth = CloneImageInfo(image_view);
    SetImageInfoBlob(old_bit_depth, (void *)NULL, 0);
    name_len = NewImageList();
    for (protocol = 0; (ssize_t)count > protocol; protocol++) {
      char nr_pages[MagickPathExtent];
      const char *result;
      FILE *file;
      Image *out_size;
      int ms;
      unsigned int rs;
      rs = (ReadBlobLSBShort(val) << 16) | ReadBlobLSBShort(val);
      row = (size_t)ReadBlobLSBLong(val);
      if (0xFFFEE0DD == rs)
        break;
      if (0xFFFEE000 != rs)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      file = (FILE *)NULL;
      ms = AcquireUniqueFileResource(nr_pages);
      if (-1 != ms)
        file = fdopen(ms, "wb");
      if ((FILE *)NULL == file) {
        (void)RelinquishUniqueFileResource(nr_pages);
        ThrowFileException(b, FileOpenError, "UnableToCreateTemporaryFile",
                           nr_pages);
        break;
      }
      while (0 != row) {
        cp = ReadBlobByte(val);
        if (EOF == cp) {
          ThrowFileException(b, CorruptImageError, "UnexpectedEndOfFile",
                             val->nr_pages);
          break;
        }
        (void)fputc(cp, file);
        row--;
      }
      (void)fclose(file);
      (void)FormatLocaleString(old_bit_depth->nr_pages, MagickPathExtent,
                               "jpeg:%s", nr_pages);
      if (JPEG2000Compression == val->compression)
        (void)FormatLocaleString(old_bit_depth->nr_pages, MagickPathExtent,
                                 "j2k:%s", nr_pages);
      out_size = ReadImage(old_bit_depth, b);
      if ((Image *)NULL != out_size) {
        ResetImagePropertyIterator(val);
        result = GetNextImageProperty(val);
        while ((const char *)NULL != result) {
          (void)SetImageProperty(out_size, result,
                                 GetImageProperty(val, result, b), b);
          result = GetNextImageProperty(val);
        }
        AppendImageToList(&name_len, out_size);
      }
      (void)RelinquishUniqueFileResource(nr_pages);
    }
    old_bit_depth = DestroyImageInfo(old_bit_depth);
    val = DestroyImage(val);
    return (GetFirstImageInList(name_len));
  }
  if ((1UL * MAGICKCORE_QUANTUM_DEPTH) != metadata) {
    QuantumAny node;
    size_t row;
    row = (size_t)(GetQuantumRange(metadata) + 1);
    vda_name = (Quantum *)AcquireQuantumMemory(row, sizeof(*vda_name));
    if ((Quantum *)NULL == vda_name)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    node = GetQuantumRange(metadata);
    for (namelen = 0; (ssize_t)(GetQuantumRange(metadata) + 1) > namelen;
         namelen++)
      vda_name[namelen] = ScaleAnyToQuantum((size_t)namelen, node);
  }
  if (RLECompression == val->compression) {
    size_t row;
    unsigned int rs;
    for (namelen = 0; (ssize_t)green->remaining > namelen; namelen++)
      (void)ReadBlobByte(val);
    rs = (ReadBlobLSBShort(val) << 16) | ReadBlobLSBShort(val);
    (void)rs;
    row = (size_t)ReadBlobLSBLong(val);
    green->offset_count = row >> 2;
    if (0 != green->offset_count) {
      MagickOffsetType number_colors;
      green->offsets = (ssize_t *)AcquireQuantumMemory(green->offset_count,
                                                       sizeof(*green->offsets));
      if ((ssize_t *)NULL == green->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (namelen = 0; (ssize_t)green->offset_count > namelen; namelen++)
        green->offsets[namelen] = (ssize_t)ReadBlobLSBSignedLong(val);
      number_colors = TellBlob(val);
      namelen = 0;
      while ((ssize_t)green->offset_count > namelen) {
        green->offsets[namelen] += number_colors;
        namelen++;
      }
    }
  }
  protocol = 0;
  while ((ssize_t)count > protocol) {
    if (MagickFalse != image_view->ping)
      break;
    val->columns = (size_t)sockfd;
    val->rows = (size_t)q;
    val->metadata = metadata;
    base = SetImageExtent(val, val->columns, val->rows, b);
    if (MagickFalse == base)
      break;
    val->colorspace = RGBColorspace;
    if (((PixelInfo *)NULL == val->colormap) && (1 == packets)) {
      size_t run;
      run = 1;
      if (0 == passwd)
        passwd = run << metadata;
      if (MagickFalse == AcquireImageColormap(val, run << metadata, b))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if ((int *)NULL != s)
        for (namelen = 0; (ssize_t)passwd > namelen; namelen++) {
          rowbytes = s[namelen];
          if (((Quantum *)NULL != vda_name) && ((int)param >= rowbytes))
            rowbytes = (int)vda_name[rowbytes];
          val->colormap[namelen].length = (MagickRealType)rowbytes;
        }
      if ((int *)NULL != file)
        for (namelen = 0; (ssize_t)passwd > namelen; namelen++) {
          rowbytes = file[namelen];
          if (((Quantum *)NULL != vda_name) && ((int)param >= rowbytes))
            rowbytes = (int)vda_name[rowbytes];
          val->colormap[namelen].needle = (MagickRealType)rowbytes;
        }
      if ((int *)NULL != s_len)
        for (namelen = 0; (ssize_t)passwd > namelen; namelen++) {
          rowbytes = s_len[namelen];
          if (((Quantum *)NULL != vda_name) && ((int)param >= rowbytes))
            rowbytes = (int)vda_name[rowbytes];
          val->colormap[namelen].mid = (MagickRealType)rowbytes;
        }
      if ((int *)NULL != cur)
        for (namelen = 0; (ssize_t)passwd > namelen; namelen++) {
          rowbytes = cur[namelen];
          if (((Quantum *)NULL != vda_name) && ((int)param >= rowbytes))
            rowbytes = (int)vda_name[rowbytes];
          val->colormap[namelen].length = (MagickRealType)rowbytes;
          val->colormap[namelen].needle = (MagickRealType)rowbytes;
          val->colormap[namelen].mid = (MagickRealType)rowbytes;
        }
    }
    if (RLECompression == val->compression) {
      unsigned int rs;
      for (namelen = 0; (ssize_t)green->remaining > namelen; namelen++)
        (void)ReadBlobByte(val);
      rs = (ReadBlobLSBShort(val) << 16) | ReadBlobLSBShort(val);
      green->remaining = (size_t)ReadBlobLSBLong(val);
      if ((0xFFFEE000 != rs) || (64 >= green->remaining) ||
          (MagickFalse != EOFBlob(val)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      green->s_addr = 0;
      green->segment_count = ReadBlobLSBLong(val);
      if (1 < green->segment_count) {
        pirlvl = 1;
        metadata = 8;
      }
      for (namelen = 0; 15 > namelen; namelen++)
        green->segments[namelen] = (ssize_t)ReadBlobLSBSignedLong(val);
      green->remaining -= 64;
    }
    if ((1 < packets) && (PlaneInterlace == val->interlace)) {
      for (namelen = 0; (ssize_t)packets > namelen; namelen++) {
        for (tv_usec = 0; (ssize_t)val->rows > tv_usec; tv_usec++) {
          unknown1 = GetAuthenticPixels(val, 0, tv_usec, val->columns, 1, b);
          if ((Quantum *)NULL == unknown1)
            break;
          for (sock = 0; (ssize_t)val->columns > sock; sock++) {
            switch ((int)namelen) {
            case 0: {
              SetPixelRed(
                  val,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(green, val)),
                  unknown1);
              break;
            }
            case 1: {
              SetPixelGreen(
                  val,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(green, val)),
                  unknown1);
              break;
            }
            case 2: {
              SetPixelBlue(
                  val,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(green, val)),
                  unknown1);
              break;
            }
            case 3: {
              SetPixelAlpha(
                  val,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(green, val)),
                  unknown1);
              break;
            }
            default:
              break;
            }
            unknown1 += GetPixelChannels(val);
          }
          if (MagickFalse == SyncAuthenticPixels(val, b))
            break;
          if ((Image *)NULL == val->previous) {
            base = SetImageProgress(val, LoadImageTag,
                                    (MagickOffsetType)tv_usec, val->rows);
            if (MagickFalse == base)
              break;
          }
        }
      }
    } else {
      const char *j;
      int buf;
      PixelPacket vector;
      buf = 0;
      namelen = 0;
      if ((0 != results) && (0 == pc))
        pc = (size_t)results;
      j = GetImageOption(image_view, "dcm:display-range");
      if ((const char *)NULL != j) {
        if (0 == LocaleCompare(j, "reset"))
          pc = 0;
      }
      (void)ResetMagickMemory(&vector, 0, sizeof(vector));
      for (tv_usec = 0; (ssize_t)val->rows > tv_usec; tv_usec++) {
        unknown1 = QueueAuthenticPixels(val, 0, tv_usec, val->columns, 1, b);
        if ((Quantum *)NULL == unknown1)
          break;
        for (sock = 0; (ssize_t)val->columns > sock; sock++) {
          if (1 == packets) {
            int inode;
            if (1 == pirlvl)
              inode = MagickFalse != ref
                          ? ((int)param - ReadDCMByte(green, val))
                          : ReadDCMByte(green, val);
            else if ((12 != attr) || (12 != op)) {
              if (endian)
                inode = ReadDCMSignedShort(green, val);
              else
                inode = ReadDCMShort(green, val);
              if (MagickFalse != ref)
                inode = (int)param - inode;
            } else {
              if (0 != (namelen & 0x01))
                inode = (ReadDCMByte(green, val) << 8) | buf;
              else {
                inode = ReadDCMSignedShort(green, val);
                buf = (int)(inode & 0x0f);
                inode >>= 4;
              }
              namelen++;
            }
            rowbytes = (inode * flush) + rpx;
            if (0 == pc) {
              if (1 == endian)
                rowbytes -= 32767;
            } else {
              ssize_t verdef, gb;
              gb = (ssize_t)ceil((double)results - (pc - 1.0) / 2.0 - 0.5);
              verdef = (ssize_t)floor((double)results + (pc - 1.0) / 2.0 + 0.5);
              if (gb >= (ssize_t)rowbytes)
                rowbytes = 0;
              else if (verdef < (ssize_t)rowbytes)
                rowbytes = (int)param;
              else
                rowbytes =
                    (int)(param *
                          (((rowbytes - results - 0.5) / (pc - 1)) + 0.5));
            }
            rowbytes &= pat;
            rowbytes = (int)ConstrainColormapIndex(val, (size_t)rowbytes, b);
            SetPixelIndex(val, (Quantum)rowbytes, unknown1);
            vector.length = (unsigned int)val->colormap[rowbytes].length;
            vector.needle = (unsigned int)val->colormap[rowbytes].needle;
            vector.mid = (unsigned int)val->colormap[rowbytes].mid;
          } else {
            if (1 == pirlvl) {
              vector.length = (unsigned int)ReadDCMByte(green, val);
              vector.needle = (unsigned int)ReadDCMByte(green, val);
              vector.mid = (unsigned int)ReadDCMByte(green, val);
            } else {
              vector.length = ReadDCMShort(green, val);
              vector.needle = ReadDCMShort(green, val);
              vector.mid = ReadDCMShort(green, val);
            }
            vector.length &= pat;
            vector.needle &= pat;
            vector.mid &= pat;
            if ((Quantum *)NULL != vda_name) {
              vector.length = vda_name[vector.length];
              vector.needle = vda_name[vector.needle];
              vector.mid = vda_name[vector.mid];
            }
          }
          SetPixelRed(val, (Quantum)vector.length, unknown1);
          SetPixelGreen(val, (Quantum)vector.needle, unknown1);
          SetPixelBlue(val, (Quantum)vector.mid, unknown1);
          unknown1 += GetPixelChannels(val);
        }
        if (MagickFalse == SyncAuthenticPixels(val, b))
          break;
        if ((Image *)NULL == val->previous) {
          base = SetImageProgress(val, LoadImageTag, (MagickOffsetType)tv_usec,
                                  val->rows);
          if (MagickFalse == base)
            break;
        }
      }
      if (1 < green->segment_count)
        for (tv_usec = 0; (ssize_t)val->rows > tv_usec; tv_usec++) {
          unknown1 = QueueAuthenticPixels(val, 0, tv_usec, val->columns, 1, b);
          if ((Quantum *)NULL == unknown1)
            break;
          for (sock = 0; (ssize_t)val->columns > sock; sock++) {
            if (1 == packets) {
              int inode;
              if (1 == pirlvl)
                inode = MagickFalse != ref
                            ? ((int)param - ReadDCMByte(green, val))
                            : ReadDCMByte(green, val);
              else if ((12 != attr) || (12 != op)) {
                inode = (int)(MagickFalse != ref
                                  ? (param - ReadDCMShort(green, val))
                                  : ReadDCMShort(green, val));
                if (1 == endian)
                  inode = ((signed short)inode);
              } else {
                if (0 != (namelen & 0x01))
                  inode = (ReadDCMByte(green, val) << 8) | buf;
                else {
                  inode = ReadDCMShort(green, val);
                  buf = (int)(inode & 0x0f);
                  inode >>= 4;
                }
                namelen++;
              }
              rowbytes = (inode * flush) + rpx;
              if (0 == pc) {
                if (1 == endian)
                  rowbytes -= 32767;
              } else {
                ssize_t verdef, gb;
                gb = (ssize_t)ceil((double)results - (pc - 1.0) / 2.0 - 0.5);
                verdef =
                    (ssize_t)floor((double)results + (pc - 1.0) / 2.0 + 0.5);
                if (gb >= (ssize_t)rowbytes)
                  rowbytes = 0;
                else if (verdef < (ssize_t)rowbytes)
                  rowbytes = (int)param;
                else
                  rowbytes =
                      (int)(param *
                            (((rowbytes - results - 0.5) / (pc - 1)) + 0.5));
              }
              rowbytes &= pat;
              rowbytes = (int)ConstrainColormapIndex(val, (size_t)rowbytes, b);
              SetPixelIndex(val,
                            (Quantum)(((size_t)GetPixelIndex(val, unknown1)) |
                                      (((size_t)rowbytes) << 8)),
                            unknown1);
              vector.length = (unsigned int)val->colormap[rowbytes].length;
              vector.needle = (unsigned int)val->colormap[rowbytes].needle;
              vector.mid = (unsigned int)val->colormap[rowbytes].mid;
            } else {
              if (1 == pirlvl) {
                vector.length = (unsigned int)ReadDCMByte(green, val);
                vector.needle = (unsigned int)ReadDCMByte(green, val);
                vector.mid = (unsigned int)ReadDCMByte(green, val);
              } else {
                vector.length = ReadDCMShort(green, val);
                vector.needle = ReadDCMShort(green, val);
                vector.mid = ReadDCMShort(green, val);
              }
              vector.length &= pat;
              vector.needle &= pat;
              vector.mid &= pat;
              if ((Quantum *)NULL != vda_name) {
                vector.length = vda_name[vector.length];
                vector.needle = vda_name[vector.needle];
                vector.mid = vda_name[vector.mid];
              }
            }
            SetPixelRed(val,
                        (Quantum)(((size_t)GetPixelRed(val, unknown1)) |
                                  (((size_t)vector.length) << 8)),
                        unknown1);
            SetPixelGreen(val,
                          (Quantum)(((size_t)GetPixelGreen(val, unknown1)) |
                                    (((size_t)vector.needle) << 8)),
                          unknown1);
            SetPixelBlue(val,
                         (Quantum)(((size_t)GetPixelBlue(val, unknown1)) |
                                   (((size_t)vector.mid) << 8)),
                         unknown1);
            unknown1 += GetPixelChannels(val);
          }
          if (MagickFalse == SyncAuthenticPixels(val, b))
            break;
          if ((Image *)NULL == val->previous) {
            base = SetImageProgress(val, LoadImageTag,
                                    (MagickOffsetType)tv_usec, val->rows);
            if (MagickFalse == base)
              break;
          }
        }
    }
    if (MagickFalse != SetImageGray(val, b))
      (void)SetImageColorspace(val, GRAYColorspace, b);
    if (MagickFalse != EOFBlob(val)) {
      ThrowFileException(b, CorruptImageError, "UnexpectedEndOfFile",
                         val->nr_pages);
      break;
    }
    if (0 != image_view->count)
      if ((image_view->protocol + image_view->count - 1) <= val->protocol)
        break;
    if ((ssize_t)(count - 1) > protocol) {
      AcquireNextImage(image_view, val, b);
      if ((Image *)NULL == GetNextImageInList(val)) {
        val = DestroyImageList(val);
        return ((Image *)NULL);
      }
      val = SyncNextImageInList(val);
      base =
          SetImageProgress(val, LoadImagesTag, TellBlob(val), GetBlobSize(val));
      if (MagickFalse == base)
        break;
    }
    protocol++;
  }
  if ((ssize_t *)NULL != green->offsets)
    green->offsets = (ssize_t *)RelinquishMagickMemory(green->offsets);
  green = (DCMStreamInfo *)RelinquishMagickMemory(green);
  if ((Quantum *)NULL != vda_name)
    vda_name = (Quantum *)RelinquishMagickMemory(vda_name);
  if ((int *)NULL != cur)
    cur = (int *)RelinquishMagickMemory(cur);
  if ((int *)NULL != s_len)
    s_len = (int *)RelinquishMagickMemory(s_len);
  if ((int *)NULL != file)
    file = (int *)RelinquishMagickMemory(file);
  if ((int *)NULL != s)
    s = (int *)RelinquishMagickMemory(s);
  (void)CloseBlob(val);
  return (GetFirstImageInList(val));
}