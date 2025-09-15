static Image *ReadDCMImage(const ImageInfo *rsp_iov, ExceptionInfo *error) {
  char explicit_vr[MagickPathExtent], implicit_vr[MagickPathExtent],
      magick[MagickPathExtent], next[MagickPathExtent];
  DCMStreamInfo *stream_info;
  Image *image;
  int *image, node, *pc, *packets, index, *redmap;
  MagickBooleanType explicit_file, ses, addr, sequence, net;
  MagickOffsetType settings;
  Quantum *ptr;
  register ssize_t i, debug;
  register Quantum *q;
  register unsigned char *length;
  size_t params, bytes_per_pixel, resno, first, height, length, number_pixels,
      from, nl, tc, samples_per_pixel, pi, significant_bits, status, width,
      unknown3;
  ssize_t separate, rescale_intercept, rescale_slope, scene, zfree, ldblk;
  unsigned char *data;
  unsigned short group, element;
  assert((const ImageInfo *)NULL != rsp_iov);
  assert(MagickCoreSignature == rsp_iov->signature);
  if (MagickFalse != rsp_iov->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         rsp_iov->filename);
  assert((ExceptionInfo *)NULL != error);
  assert(MagickCoreSignature == error->signature);
  image = AcquireImage(rsp_iov, error);
  status = OpenBlob(rsp_iov, image, ReadBinaryBlobMode, error);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  image->first = 8UL;
  image->endian = LSBEndian;
  stream_info = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*stream_info));
  if ((DCMStreamInfo *)NULL == stream_info)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(stream_info, 0, sizeof(*stream_info));
  separate = ReadBlob(image, 128, (unsigned char *)magick);
  if (128 != separate)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  separate = ReadBlob(image, 4, (unsigned char *)magick);
  if ((4 != separate) || (0 != LocaleNCompare(magick, "DICM", 4))) {
    settings = SeekBlob(image, 0L, SEEK_SET);
    if (0 > settings)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  (void)CopyMagickString(next, "MONOCHROME1 ", MagickPathExtent);
  params = 8;
  bytes_per_pixel = 1;
  addr = MagickFalse;
  data = (unsigned char *)NULL;
  first = 8;
  element = 0;
  explicit_vr[2] = '   \ 0 ';
  explicit_file = MagickFalse;
  resno = 0;
  redmap = (int *)NULL;
  pc = (int *)NULL;
  image = (int *)NULL;
  packets = (int *)NULL;
  height = 0;
  from = 255UL;
  number_pixels = 0xffff;
  nl = 1;
  rescale_intercept = 0;
  rescale_slope = 1;
  samples_per_pixel = 1;
  ptr = (Quantum *)NULL;
  sequence = MagickFalse;
  pi = (~0UL);
  significant_bits = 0;
  net = MagickFalse;
  ses = MagickFalse;
  width = 0;
  zfree = 0;
  unknown3 = 0;
  for (group = 0;
       (0x7FE0 != group) || (0x0010 != element) || (MagickFalse != sequence);) {
    image->settings = (ssize_t)TellBlob(image);
    group = ReadBlobLSBShort(image);
    element = ReadBlobLSBShort(image);
    if ((0x0002 != group) && (MSBEndian == image->endian)) {
      group = (unsigned short)((group << 8) | ((group >> 8) & 0xFF));
      element = (unsigned short)((element << 8) | ((element >> 8) & 0xFF));
    }
    tc = 0;
    for (i = 0; 0xffff > dicom_info[i].group; i++)
      if ((dicom_info[i].group == group) && (dicom_info[i].element == element))
        break;
    (void)CopyMagickString(implicit_vr, dicom_info[i].vr, MagickPathExtent);
    separate = ReadBlob(image, 2, (unsigned char *)explicit_vr);
    if (2 != separate)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((MagickFalse == explicit_file) && (0x0002 != group))
      explicit_file =
          (MagickFalse != isupper((unsigned char)*explicit_vr)) &&
                  (MagickFalse != isupper((unsigned char)*(explicit_vr + 1)))
              ? MagickTrue
              : MagickFalse;
    net = ((group == 0x0002) && (ses == MagickFalse)) ||
                  (MagickFalse != explicit_file)
              ? MagickTrue
              : MagickFalse;
    if ((MagickFalse != net) && (0 == strncmp(implicit_vr, "xs", 2)))
      (void)CopyMagickString(implicit_vr, explicit_vr, MagickPathExtent);
    if ((MagickFalse == net) || (0 == strncmp(implicit_vr, "!!", 2))) {
      settings = SeekBlob(image, (MagickOffsetType)-2, SEEK_CUR);
      if (0 > settings)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      tc = 4;
    } else {
      tc = 2;
      if ((strncmp(explicit_vr, "OB", 2) == 0) ||
          (strncmp(explicit_vr, "UN", 2) == 0) ||
          (strncmp(explicit_vr, "OW", 2) == 0) ||
          (strncmp(explicit_vr, "SQ", 2) == 0)) {
        (void)ReadBlobLSBShort(image);
        tc = 4;
      }
    }
    node = 0;
    if (4 != tc)
      if (2 == tc) {
        if (0x0002 == group)
          node = ReadBlobLSBSignedShort(image);
        else
          node = ReadBlobSignedShort(image);
      } else {
        if (0x0002 == group)
          node = ReadBlobLSBSignedLong(image);
        else
          node = ReadBlobSignedLong(image);
      }
    tc = 0;
    length = 1;
    if (0 != node) {
      if ((0 == strncmp(implicit_vr, "SS", 2)) ||
          (0 == strncmp(implicit_vr, "US", 2)))
        tc = 2;
      else if ((strncmp(implicit_vr, "UL", 2) == 0) ||
               (strncmp(implicit_vr, "SL", 2) == 0) ||
               (strncmp(implicit_vr, "FL", 2) == 0))
        tc = 4;
      else if (strncmp(implicit_vr, "FD", 2) != 0)
        tc = 1;
      else
        tc = 8;
      if (~0 != node)
        length = (size_t)node / tc;
      else {
        tc = 0;
        length = 0;
      }
    }
    if (MagickFalse != rsp_iov->verbose) {
      if (MagickFalse == net)
        explicit_vr[0] = '   \ 0 ';
      for (i = 0; (char *)NULL != dicom_info[i].description; i++)
        if ((group == dicom_info[i].group) &&
            (element == dicom_info[i].element))
          break;
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)image->settings, (long)length,
                             implicit_vr, explicit_vr, (unsigned long)group,
                             (unsigned long)element);
      if ((char *)NULL != dicom_info[i].description)
        (void)FormatLocaleFile(stdout, " %s", dicom_info[i].description);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((MagickFalse == sequence) && (0x7FE0 == group) && (0x0010 == element)) {
      if (MagickFalse != rsp_iov->verbose)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    }
    data = (unsigned char *)NULL;
    if ((1 == length) && (1 == tc))
      node = ReadBlobByte(image);
    else if ((1 == length) && (2 == tc)) {
      if (0x0002 == group)
        node = ReadBlobLSBSignedShort(image);
      else
        node = ReadBlobSignedShort(image);
    } else if ((length == 1) && (tc == 4)) {
      if (group == 0x0002)
        node = ReadBlobLSBSignedLong(image);
      else
        node = ReadBlobSignedLong(image);
    } else if ((tc != 0) && (length != 0)) {
      if (~length >= 1)
        data = (unsigned char *)AcquireQuantumMemory(length + 1,
                                                     tc * sizeof(*data));
      if (data == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      separate = ReadBlob(image, (size_t)tc * length, data);
      if (separate != (ssize_t)(tc * length)) {
        if (rsp_iov->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)separate, (int)tc, (int)length,
                                 (int)group);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      data[length * tc] = '   \ 0 ';
    } else if ((unsigned int)node == 0xFFFFFFFFU) {
      sequence = MagickTrue;
      continue;
    }
    if (0xFFFEE0DD == (unsigned int)((group << 16) | element)) {
      if ((unsigned char *)NULL != data)
        data = (unsigned char *)RelinquishMagickMemory(data);
      sequence = MagickFalse;
      continue;
    }
    if (MagickFalse != sequence) {
      if ((unsigned char *)NULL != data)
        data = (unsigned char *)RelinquishMagickMemory(data);
      continue;
    }
    switch (group) {
    case 0x0002: {
      switch (element) {
      case 0x0010: {
        char transfer_syntax[MagickPathExtent];
        if ((node == 0) && (ses == MagickFalse)) {
          ses = MagickTrue;
          (void)SeekBlob(image, (MagickOffsetType)0, SEEK_SET);
          group = 0;
          element = 0;
          if (rsp_iov->verbose != MagickFalse)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *transfer_syntax = '   \ 0 ';
        if (data != (unsigned char *)NULL)
          (void)CopyMagickString(transfer_syntax, (char *)data,
                                 MagickPathExtent);
        if (rsp_iov->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)transfer_syntax);
        if (strncmp(transfer_syntax, "1.2.840.10008.1.2", 17) == 0) {
          int separate, subtype, cid;
          cid = 1;
          subtype = 0;
          if (strlen(transfer_syntax) > 17) {
            separate = sscanf(transfer_syntax + 17, ".%d.%d", &cid, &subtype);
            if (separate < 1)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (cid) {
          case 1: {
            image->endian = LSBEndian;
            break;
          }
          case 2: {
            image->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((subtype >= 80) && (subtype <= 81))
              image->compression = JPEGCompression;
            else if ((subtype >= 90) && (subtype <= 93))
              image->compression = JPEG2000Compression;
            else
              image->compression = JPEGCompression;
            break;
          }
          case 5: {
            image->compression = RLECompression;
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
      switch (element) {
      case 0x0002: {
        samples_per_pixel = (size_t)node;
        break;
      }
      case 0x0004: {
        if (data == (unsigned char *)NULL)
          break;
        for (i = 0; i < (ssize_t)MagickMin(length, MagickPathExtent - 1); i++)
          next[i] = (char)data[i];
        next[i] = '   \ 0 ';
        addr =
            LocaleCompare(next, "MONOCHROME1 ") == 0 ? MagickTrue : MagickFalse;
        break;
      }
      case 0x0006: {
        if (node == 1)
          image->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: {
        if (data == (unsigned char *)NULL)
          break;
        nl = StringToUnsignedLong((char *)data);
        break;
      }
      case 0x0010: {
        height = (size_t)node;
        break;
      }
      case 0x0011: {
        width = (size_t)node;
        break;
      }
      case 0x0100: {
        params = (size_t)node;
        bytes_per_pixel = 1;
        if (node > 8)
          bytes_per_pixel = 2;
        first = params;
        if (first > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        from = (1UL << params) - 1;
        break;
      }
      case 0x0101: {
        significant_bits = (size_t)node;
        bytes_per_pixel = 1;
        if (significant_bits > 8)
          bytes_per_pixel = 2;
        first = significant_bits;
        if (first > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        from = (1UL << significant_bits) - 1;
        number_pixels = (size_t)GetQuantumRange(significant_bits);
        break;
      }
      case 0x0102: {
        break;
      }
      case 0x0103: {
        pi = (size_t)node;
        break;
      }
      case 0x1050: {
        if (data != (unsigned char *)NULL)
          zfree = (ssize_t)StringToLong((char *)data);
        break;
      }
      case 0x1051: {
        if (data != (unsigned char *)NULL)
          unknown3 = StringToUnsignedLong((char *)data);
        break;
      }
      case 0x1052: {
        if (data != (unsigned char *)NULL)
          rescale_intercept = (ssize_t)StringToLong((char *)data);
        break;
      }
      case 0x1053: {
        if (data != (unsigned char *)NULL)
          rescale_slope = (ssize_t)StringToLong((char *)data);
        break;
      }
      case 0x1200:
      case 0x3006: {
        if (data == (unsigned char *)NULL)
          break;
        resno = (size_t)(length / bytes_per_pixel);
        node = (int)resno;
        packets = (int *)AcquireQuantumMemory((size_t)resno, sizeof(*packets));
        if (packets == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        i = 0;
        while (i < (ssize_t)resno) {
          if (bytes_per_pixel != 1)
            packets[i] = (int)((short *)data)[i];
          else
            packets[i] = (int)data[i];
          i++;
        }
        break;
      }
      case 0x1201: {
        unsigned short index;
        if (data == (unsigned char *)NULL)
          break;
        resno = (size_t)(length / 2);
        node = (int)resno;
        redmap = (int *)AcquireQuantumMemory((size_t)resno, sizeof(*redmap));
        if (redmap == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        length = data;
        i = 0;
        while (i < (ssize_t)resno) {
          if (image->endian != MSBEndian)
            index = (unsigned short)(*length | (*(length + 1) << 8));
          else
            index = (unsigned short)((*length << 8) | *(length + 1));
          redmap[i] = (int)index;
          length += 2;
          i++;
        }
        break;
      }
      case 0x1202: {
        unsigned short index;
        if (data == (unsigned char *)NULL)
          break;
        resno = (size_t)(length / 2);
        node = (int)resno;
        pc = (int *)AcquireQuantumMemory((size_t)resno, sizeof(*pc));
        if (pc == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        length = data;
        for (i = 0; i < (ssize_t)resno; i++) {
          if (image->endian == MSBEndian)
            index = (unsigned short)((*length << 8) | *(length + 1));
          else
            index = (unsigned short)(*length | (*(length + 1) << 8));
          pc[i] = (int)index;
          length += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short index;
        if (data == (unsigned char *)NULL)
          break;
        resno = (size_t)(length / 2);
        node = (int)resno;
        image = (int *)AcquireQuantumMemory((size_t)resno, sizeof(*image));
        if (image == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        length = data;
        for (i = 0; i < (ssize_t)resno; i++) {
          if (image->endian == MSBEndian)
            index = (unsigned short)((*length << 8) | *(length + 1));
          else
            index = (unsigned short)(*length | (*(length + 1) << 8));
          image[i] = (int)index;
          length += 2;
        }
        break;
      }
      default:
        break;
      }
      break;
    }
    case 0x2050: {
      switch (element) {
      case 0x0020: {
        if ((data != (unsigned char *)NULL) &&
            (strncmp((char *)data, "INVERSE", 7) == 0))
          addr = MagickTrue;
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
    if ((unsigned char *)NULL != data) {
      char *attribute;
      for (i = 0; (char *)NULL != dicom_info[i].description; i++)
        if ((group == dicom_info[i].group) &&
            (element == dicom_info[i].element))
          break;
      if ((char *)NULL != dicom_info[i].description) {
        attribute = AcquireString("dcm:");
        (void)ConcatenateString(&attribute, dicom_info[i].description);
        i = 0;
        while ((ssize_t)MagickMax(length, 4) > i) {
          if (isprint((int)data[i]) == MagickFalse)
            break;
          i++;
        }
        if ((i == (ssize_t)length) || (length > 4)) {
          (void)SubstituteString(&attribute, " ", "");
          (void)SetImageProperty(image, attribute, (char *)data, error);
        }
        attribute = DestroyString(attribute);
      }
    }
    if (MagickFalse != rsp_iov->verbose) {
      if ((unsigned char *)NULL != data) {
        i = 0;
        while (i < (ssize_t)MagickMax(length, 4)) {
          if (isprint((int)data[i]) == MagickFalse)
            break;
          i++;
        }
        if ((i != (ssize_t)length) && (length <= 4)) {
          ssize_t mod;
          node = 0;
          mod = (ssize_t)length - 1;
          while (mod >= 0) {
            node = (256 * node + data[mod]);
            mod--;
          }
          (void)FormatLocaleFile(stdout, "%d", node);
        } else
          i = 0;
        while (i < (ssize_t)length) {
          if (isprint((int)data[i]) == MagickFalse)
            (void)FormatLocaleFile(stdout, "%c", '   . ');
          else
            (void)FormatLocaleFile(stdout, "%c", data[i]);
          i++;
        }
        (void)FormatLocaleFile(stdout, "\n");
      } else
        (void)FormatLocaleFile(stdout, "%d\n", node);
    }
    if ((unsigned char *)NULL != data)
      data = (unsigned char *)RelinquishMagickMemory(data);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(error, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
  }
  if ((0 == width) || (0 == height))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  image->columns = (size_t)width;
  image->rows = (size_t)height;
  if (0xffff == pi)
    pi = (size_t)(16 == significant_bits ? 1 : 0);
  if ((JPEGCompression == image->compression) ||
      (JPEG2000Compression == image->compression)) {
    Image *bit;
    ImageInfo *nb_sections;
    int pixels;
    size_t length;
    unsigned int section_name;
    for (i = 0; (ssize_t)stream_info->remaining > i; i++)
      (void)ReadBlobByte(image);
    section_name = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
    (void)section_name;
    length = (size_t)ReadBlobLSBLong(image);
    stream_info->offset_count = length >> 2;
    if (0 != stream_info->offset_count) {
      MagickOffsetType settings;
      stream_info->offsets = (ssize_t *)AcquireQuantumMemory(
          stream_info->offset_count, sizeof(*stream_info->offsets));
      if ((ssize_t *)NULL == stream_info->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      i = 0;
      while ((ssize_t)stream_info->offset_count > i) {
        stream_info->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(image);
        i++;
      }
      settings = TellBlob(image);
      i = 0;
      while ((ssize_t)stream_info->offset_count > i) {
        stream_info->offsets[i] += settings;
        i++;
      }
    }
    nb_sections = CloneImageInfo(rsp_iov);
    SetImageInfoBlob(nb_sections, (void *)NULL, 0);
    bit = NewImageList();
    scene = 0;
    while ((ssize_t)nl > scene) {
      char filename[MagickPathExtent];
      const char *sdb_verdef;
      FILE *file;
      Image *x;
      int unique_file;
      unsigned int section_name;
      section_name = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
      length = (size_t)ReadBlobLSBLong(image);
      if (0xFFFEE0DD == section_name)
        break;
      if (0xFFFEE000 != section_name)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      file = (FILE *)NULL;
      unique_file = AcquireUniqueFileResource(filename);
      if (-1 != unique_file)
        file = fdopen(unique_file, "wb");
      if ((FILE *)NULL == file) {
        (void)RelinquishUniqueFileResource(filename);
        ThrowFileException(error, FileOpenError, "UnableToCreateTemporaryFile",
                           filename);
        break;
      }
      for (; 0 != length; length--) {
        pixels = ReadBlobByte(image);
        if (EOF == pixels) {
          ThrowFileException(error, CorruptImageError, "UnexpectedEndOfFile",
                             image->filename);
          break;
        }
        (void)fputc(pixels, file);
      }
      (void)fclose(file);
      (void)FormatLocaleString(nb_sections->filename, MagickPathExtent,
                               "jpeg:%s", filename);
      if (JPEG2000Compression == image->compression)
        (void)FormatLocaleString(nb_sections->filename, MagickPathExtent,
                                 "j2k:%s", filename);
      x = ReadImage(nb_sections, error);
      if ((Image *)NULL != x) {
        ResetImagePropertyIterator(image);
        sdb_verdef = GetNextImageProperty(image);
        while ((const char *)NULL != sdb_verdef) {
          (void)SetImageProperty(
              x, sdb_verdef, GetImageProperty(image, sdb_verdef, error), error);
          sdb_verdef = GetNextImageProperty(image);
        }
        AppendImageToList(&bit, x);
      }
      (void)RelinquishUniqueFileResource(filename);
      scene++;
    }
    nb_sections = DestroyImageInfo(nb_sections);
    image = DestroyImage(image);
    return (GetFirstImageInList(bit));
  }
  if ((1UL * MAGICKCORE_QUANTUM_DEPTH) != first) {
    QuantumAny opt;
    size_t length;
    length = (size_t)(GetQuantumRange(first) + 1);
    ptr = (Quantum *)AcquireQuantumMemory(length, sizeof(*ptr));
    if ((Quantum *)NULL == ptr)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    opt = GetQuantumRange(first);
    for (i = 0; (ssize_t)GetQuantumRange(first) >= i; i++)
      ptr[i] = ScaleAnyToQuantum((size_t)i, opt);
  }
  if (RLECompression == image->compression) {
    size_t length;
    unsigned int section_name;
    for (i = 0; (ssize_t)stream_info->remaining > i; i++)
      (void)ReadBlobByte(image);
    section_name = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
    (void)section_name;
    length = (size_t)ReadBlobLSBLong(image);
    stream_info->offset_count = length >> 2;
    if (0 != stream_info->offset_count) {
      MagickOffsetType settings;
      stream_info->offsets = (ssize_t *)AcquireQuantumMemory(
          stream_info->offset_count, sizeof(*stream_info->offsets));
      if ((ssize_t *)NULL == stream_info->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      i = 0;
      while ((ssize_t)stream_info->offset_count > i) {
        stream_info->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(image);
        i++;
      }
      settings = TellBlob(image);
      i = 0;
      while ((ssize_t)stream_info->offset_count > i) {
        stream_info->offsets[i] += settings;
        i++;
      }
    }
  }
  for (scene = 0; (ssize_t)nl > scene; scene++) {
    if (MagickFalse != rsp_iov->ping)
      break;
    image->columns = (size_t)width;
    image->rows = (size_t)height;
    image->first = first;
    status = SetImageExtent(image, image->columns, image->rows, error);
    if (MagickFalse == status)
      break;
    image->colorspace = RGBColorspace;
    if (((PixelInfo *)NULL == image->colormap) && (1 == samples_per_pixel)) {
      size_t one;
      one = 1;
      if (0 == resno)
        resno = one << first;
      if (MagickFalse == AcquireImageColormap(image, one << first, error))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if ((int *)NULL != redmap)
        i = 0;
      while ((ssize_t)resno > i) {
        index = redmap[i];
        if ((ptr != (Quantum *)NULL) && (index <= (int)from))
          index = (int)ptr[index];
        image->colormap[i].r = (MagickRealType)index;
        i++;
      }
      if ((int *)NULL != pc)
        for (i = 0; (ssize_t)resno > i; i++) {
          index = pc[i];
          if ((ptr != (Quantum *)NULL) && (index <= (int)from))
            index = (int)ptr[index];
          image->colormap[i].green = (MagickRealType)index;
        }
      if ((int *)NULL != image)
        i = 0;
      while ((ssize_t)resno > i) {
        index = image[i];
        if ((ptr != (Quantum *)NULL) && (index <= (int)from))
          index = (int)ptr[index];
        image->colormap[i].blue = (MagickRealType)index;
        i++;
      }
      if ((int *)NULL != packets)
        for (i = 0; (ssize_t)resno > i; i++) {
          index = packets[i];
          if ((ptr != (Quantum *)NULL) && (index <= (int)from))
            index = (int)ptr[index];
          image->colormap[i].r = (MagickRealType)index;
          image->colormap[i].green = (MagickRealType)index;
          image->colormap[i].blue = (MagickRealType)index;
        }
    }
    if (RLECompression == image->compression) {
      unsigned int section_name;
      i = 0;
      while ((ssize_t)stream_info->remaining > i) {
        (void)ReadBlobByte(image);
        i++;
      }
      section_name = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
      stream_info->remaining = (size_t)ReadBlobLSBLong(image);
      if ((section_name != 0xFFFEE000) || (stream_info->remaining <= 64) ||
          (MagickFalse != EOFBlob(image)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      stream_info->separate = 0;
      stream_info->segment_count = ReadBlobLSBLong(image);
      if (1 < stream_info->segment_count) {
        bytes_per_pixel = 1;
        first = 8;
      }
      i = 0;
      while (15 > i) {
        stream_info->segments[i] = (ssize_t)ReadBlobLSBSignedLong(image);
        i++;
      }
      stream_info->remaining -= 64;
    }
    if ((1 < samples_per_pixel) && (PlaneInterlace == image->interlace)) {
      i = 0;
      while ((ssize_t)samples_per_pixel > i) {
        for (ldblk = 0; (ssize_t)image->rows > ldblk; ldblk++) {
          q = GetAuthenticPixels(image, 0, ldblk, image->columns, 1, error);
          if (q == (Quantum *)NULL)
            break;
          for (debug = 0; debug < (ssize_t)image->columns; debug++) {
            switch ((int)i) {
            case 0: {
              SetPixelRed(image,
                          ScaleCharToQuantum(
                              (unsigned char)ReadDCMByte(stream_info, image)),
                          q);
              break;
            }
            case 1: {
              SetPixelGreen(image,
                            ScaleCharToQuantum(
                                (unsigned char)ReadDCMByte(stream_info, image)),
                            q);
              break;
            }
            case 2: {
              SetPixelBlue(image,
                           ScaleCharToQuantum(
                               (unsigned char)ReadDCMByte(stream_info, image)),
                           q);
              break;
            }
            case 3: {
              SetPixelAlpha(image,
                            ScaleCharToQuantum(
                                (unsigned char)ReadDCMByte(stream_info, image)),
                            q);
              break;
            }
            default:
              break;
            }
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, error) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(image, LoadImageTag,
                                      (MagickOffsetType)ldblk, image->rows);
            if (status == MagickFalse)
              break;
          }
        }
        i++;
      }
    } else {
      const char *option;
      int tile_width;
      PixelPacket end;
      tile_width = 0;
      i = 0;
      if ((zfree != 0) && (unknown3 == 0))
        unknown3 = (size_t)zfree;
      option = GetImageOption(rsp_iov, "dcm:display-range");
      if ((const char *)NULL != option) {
        if (LocaleCompare(option, "reset") == 0)
          unknown3 = 0;
      }
      (void)ResetMagickMemory(&end, 0, sizeof(end));
      for (ldblk = 0; (ssize_t)image->rows > ldblk; ldblk++) {
        q = QueueAuthenticPixels(image, 0, ldblk, image->columns, 1, error);
        if (q == (Quantum *)NULL)
          break;
        for (debug = 0; (ssize_t)image->columns > debug; debug++) {
          if (samples_per_pixel == 1) {
            int b;
            if (bytes_per_pixel == 1)
              b = addr != MagickFalse
                      ? ((int)from - ReadDCMByte(stream_info, image))
                      : ReadDCMByte(stream_info, image);
            else if ((params != 12) || (significant_bits != 12)) {
              if (pi)
                b = ReadDCMSignedShort(stream_info, image);
              else
                b = ReadDCMShort(stream_info, image);
              if (addr != MagickFalse)
                b = (int)from - b;
            } else {
              if ((i & 0x01) != 0)
                b = (ReadDCMByte(stream_info, image) << 8) | tile_width;
              else {
                b = ReadDCMSignedShort(stream_info, image);
                tile_width = (int)(b & 0x0f);
                b >>= 4;
              }
              i++;
            }
            index = (b * rescale_slope) + rescale_intercept;
            if (unknown3 == 0) {
              if (pi == 1)
                index -= 32767;
            } else {
              ssize_t window_max, window_min;
              window_min =
                  (ssize_t)ceil((double)zfree - (unknown3 - 1.0) / 2.0 - 0.5);
              window_max =
                  (ssize_t)floor((double)zfree + (unknown3 - 1.0) / 2.0 + 0.5);
              if ((ssize_t)index <= window_min)
                index = 0;
              else if ((ssize_t)index > window_max)
                index = (int)from;
              else
                index = (int)(from *
                              (((index - zfree - 0.5) / (unknown3 - 1)) + 0.5));
            }
            index &= number_pixels;
            index = (int)ConstrainColormapIndex(image, (size_t)index, error);
            SetPixelIndex(image, (Quantum)index, q);
            end.r = (unsigned int)image->colormap[index].r;
            end.green = (unsigned int)image->colormap[index].green;
            end.blue = (unsigned int)image->colormap[index].blue;
          } else {
            if (bytes_per_pixel == 1) {
              end.r = (unsigned int)ReadDCMByte(stream_info, image);
              end.green = (unsigned int)ReadDCMByte(stream_info, image);
              end.blue = (unsigned int)ReadDCMByte(stream_info, image);
            } else {
              end.r = ReadDCMShort(stream_info, image);
              end.green = ReadDCMShort(stream_info, image);
              end.blue = ReadDCMShort(stream_info, image);
            }
            end.r &= number_pixels;
            end.green &= number_pixels;
            end.blue &= number_pixels;
            if (ptr != (Quantum *)NULL) {
              if (end.r <= GetQuantumRange(first))
                end.r = ptr[end.r];
              if (end.green <= GetQuantumRange(first))
                end.green = ptr[end.green];
              if (end.blue <= GetQuantumRange(first))
                end.blue = ptr[end.blue];
            }
          }
          SetPixelRed(image, (Quantum)end.r, q);
          SetPixelGreen(image, (Quantum)end.green, q);
          SetPixelBlue(image, (Quantum)end.blue, q);
          q += GetPixelChannels(image);
        }
        if (SyncAuthenticPixels(image, error) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, LoadImageTag,
                                    (MagickOffsetType)ldblk, image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      if (1 < stream_info->segment_count)
        for (ldblk = 0; (ssize_t)image->rows > ldblk; ldblk++) {
          q = QueueAuthenticPixels(image, 0, ldblk, image->columns, 1, error);
          if (q == (Quantum *)NULL)
            break;
          debug = 0;
          while (debug < (ssize_t)image->columns) {
            if (samples_per_pixel == 1) {
              int b;
              if (bytes_per_pixel == 1)
                b = addr != MagickFalse
                        ? ((int)from - ReadDCMByte(stream_info, image))
                        : ReadDCMByte(stream_info, image);
              else if ((params != 12) || (significant_bits != 12)) {
                b = (int)(addr != MagickFalse
                              ? (from - ReadDCMShort(stream_info, image))
                              : ReadDCMShort(stream_info, image));
                if (pi == 1)
                  b = ((signed short)b);
              } else {
                if ((i & 0x01) != 0)
                  b = (ReadDCMByte(stream_info, image) << 8) | tile_width;
                else {
                  b = ReadDCMShort(stream_info, image);
                  tile_width = (int)(b & 0x0f);
                  b >>= 4;
                }
                i++;
              }
              index = (b * rescale_slope) + rescale_intercept;
              if (unknown3 == 0) {
                if (pi == 1)
                  index -= 32767;
              } else {
                ssize_t window_max, window_min;
                window_min =
                    (ssize_t)ceil((double)zfree - (unknown3 - 1.0) / 2.0 - 0.5);
                window_max = (ssize_t)floor((double)zfree +
                                            (unknown3 - 1.0) / 2.0 + 0.5);
                if ((ssize_t)index <= window_min)
                  index = 0;
                else if ((ssize_t)index > window_max)
                  index = (int)from;
                else
                  index =
                      (int)(from *
                            (((index - zfree - 0.5) / (unknown3 - 1)) + 0.5));
              }
              index &= number_pixels;
              index = (int)ConstrainColormapIndex(image, (size_t)index, error);
              SetPixelIndex(image,
                            (Quantum)(((size_t)GetPixelIndex(image, q)) |
                                      (((size_t)index) << 8)),
                            q);
              end.r = (unsigned int)image->colormap[index].r;
              end.green = (unsigned int)image->colormap[index].green;
              end.blue = (unsigned int)image->colormap[index].blue;
            } else {
              if (bytes_per_pixel == 1) {
                end.r = (unsigned int)ReadDCMByte(stream_info, image);
                end.green = (unsigned int)ReadDCMByte(stream_info, image);
                end.blue = (unsigned int)ReadDCMByte(stream_info, image);
              } else {
                end.r = ReadDCMShort(stream_info, image);
                end.green = ReadDCMShort(stream_info, image);
                end.blue = ReadDCMShort(stream_info, image);
              }
              end.r &= number_pixels;
              end.green &= number_pixels;
              end.blue &= number_pixels;
              if (ptr != (Quantum *)NULL) {
                end.r = ptr[end.r];
                end.green = ptr[end.green];
                end.blue = ptr[end.blue];
              }
            }
            SetPixelRed(image,
                        (Quantum)(((size_t)GetPixelRed(image, q)) |
                                  (((size_t)end.r) << 8)),
                        q);
            SetPixelGreen(image,
                          (Quantum)(((size_t)GetPixelGreen(image, q)) |
                                    (((size_t)end.green) << 8)),
                          q);
            SetPixelBlue(image,
                         (Quantum)(((size_t)GetPixelBlue(image, q)) |
                                   (((size_t)end.blue) << 8)),
                         q);
            q += GetPixelChannels(image);
            debug++;
          }
          if (SyncAuthenticPixels(image, error) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(image, LoadImageTag,
                                      (MagickOffsetType)ldblk, image->rows);
            if (status == MagickFalse)
              break;
          }
        }
    }
    if (MagickFalse != SetImageGray(image, error))
      (void)SetImageColorspace(image, GRAYColorspace, error);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(error, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
    if (0 != rsp_iov->nl)
      if ((rsp_iov->scene + rsp_iov->nl - 1) <= image->scene)
        break;
    if ((ssize_t)(nl - 1) > scene) {
      AcquireNextImage(rsp_iov, image, error);
      if ((Image *)NULL == GetNextImageInList(image)) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      status = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (MagickFalse == status)
        break;
    }
  }
  if ((ssize_t *)NULL != stream_info->offsets)
    stream_info->offsets =
        (ssize_t *)RelinquishMagickMemory(stream_info->offsets);
  stream_info = (DCMStreamInfo *)RelinquishMagickMemory(stream_info);
  if ((Quantum *)NULL != ptr)
    ptr = (Quantum *)RelinquishMagickMemory(ptr);
  if ((int *)NULL != packets)
    packets = (int *)RelinquishMagickMemory(packets);
  if ((int *)NULL != image)
    image = (int *)RelinquishMagickMemory(image);
  if ((int *)NULL != pc)
    pc = (int *)RelinquishMagickMemory(pc);
  if ((int *)NULL != redmap)
    redmap = (int *)RelinquishMagickMemory(redmap);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}