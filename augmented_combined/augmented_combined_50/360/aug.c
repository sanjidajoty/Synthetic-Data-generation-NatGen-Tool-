static Image *ReadDCMImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  char explicit_vr[MagickPathExtent], avctx[MagickPathExtent],
      magick[MagickPathExtent], photometric[MagickPathExtent];
  DCMStreamInfo *exception;
  Image *sbuf;
  int *bluemap, datum, *greenmap, *uc, ystep, *needle;
  MagickBooleanType explicit_file, explicit_retry, polarity, rpy, use_explicit;
  MagickOffsetType val;
  Quantum *scale;
  register ssize_t i, x;
  register Quantum *buf_size;
  register unsigned char *p;
  size_t intf, expr, colors, width, zfree, token, error, max_value, class_name,
      sp, samples_per_pixel, namelen, significant_bits, rest, width,
      window_width;
  ssize_t j, rescale_intercept, prcvind, t2, pixels, y;
  unsigned char *max;
  unsigned short group, element;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->unknown4);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  sbuf = AcquireImage(image_info, exception);
  rest = OpenBlob(image_info, sbuf, ReadBinaryBlobMode, exception);
  if (MagickFalse == rest) {
    sbuf = DestroyImageList(sbuf);
    return ((Image *)NULL);
  }
  sbuf->width = 8UL;
  sbuf->endian = LSBEndian;
  exception = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*exception));
  if ((DCMStreamInfo *)NULL == exception)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(exception, 0, sizeof(*exception));
  j = ReadBlob(sbuf, 128, (unsigned char *)magick);
  if (128 != j)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  j = ReadBlob(sbuf, 4, (unsigned char *)magick);
  if ((4 != j) || (0 != LocaleNCompare(magick, "DICM", 4))) {
    val = SeekBlob(sbuf, 0L, SEEK_SET);
    if (0 > val)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  }
  (void)CopyMagickString(photometric, "MONOCHROME1 ", MagickPathExtent);
  intf = 8;
  expr = 1;
  polarity = MagickFalse;
  max = (unsigned char *)NULL;
  width = 8;
  element = 0;
  explicit_vr[2] = '   \ 0 ';
  explicit_file = MagickFalse;
  colors = 0;
  needle = (int *)NULL;
  greenmap = (int *)NULL;
  bluemap = (int *)NULL;
  uc = (int *)NULL;
  zfree = 0;
  max_value = 255UL;
  error = 0xffff;
  class_name = 1;
  rescale_intercept = 0;
  prcvind = 1;
  samples_per_pixel = 1;
  scale = (Quantum *)NULL;
  rpy = MagickFalse;
  namelen = (~0UL);
  significant_bits = 0;
  use_explicit = MagickFalse;
  explicit_retry = MagickFalse;
  width = 0;
  pixels = 0;
  window_width = 0;
  for (group = 0;
       (0x7FE0 != group) || (0x0010 != element) || (MagickFalse != rpy);) {
    sbuf->val = (ssize_t)TellBlob(sbuf);
    group = ReadBlobLSBShort(sbuf);
    element = ReadBlobLSBShort(sbuf);
    if ((0x0002 != group) && (MSBEndian == sbuf->endian)) {
      group = (unsigned short)((group << 8) | ((group >> 8) & 0xFF));
      element = (unsigned short)((element << 8) | ((element >> 8) & 0xFF));
    }
    sp = 0;
    i = 0;
    while (0xffff > dicom_info[i].group) {
      if ((dicom_info[i].group == group) && (dicom_info[i].element == element))
        break;
      i++;
    }
    (void)CopyMagickString(avctx, dicom_info[i].vr, MagickPathExtent);
    j = ReadBlob(sbuf, 2, (unsigned char *)explicit_vr);
    if (2 != j)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((MagickFalse == explicit_file) && (0x0002 != group))
      explicit_file =
          (MagickFalse != isupper((unsigned char)*explicit_vr)) &&
                  (MagickFalse != isupper((unsigned char)*(explicit_vr + 1)))
              ? MagickTrue
              : MagickFalse;
    use_explicit = ((group == 0x0002) && (explicit_retry == MagickFalse)) ||
                           (MagickFalse != explicit_file)
                       ? MagickTrue
                       : MagickFalse;
    if ((MagickFalse != use_explicit) && (0 == strncmp(avctx, "xs", 2)))
      (void)CopyMagickString(avctx, explicit_vr, MagickPathExtent);
    if ((MagickFalse == use_explicit) || (0 == strncmp(avctx, "!!", 2))) {
      val = SeekBlob(sbuf, (MagickOffsetType)-2, SEEK_CUR);
      if (0 > val)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      sp = 4;
    } else {
      sp = 2;
      if ((strncmp(explicit_vr, "OB", 2) == 0) ||
          (strncmp(explicit_vr, "UN", 2) == 0) ||
          (strncmp(explicit_vr, "OW", 2) == 0) ||
          (strncmp(explicit_vr, "SQ", 2) == 0)) {
        (void)ReadBlobLSBShort(sbuf);
        sp = 4;
      }
    }
    datum = 0;
    if (4 != sp)
      if (2 == sp) {
        if (0x0002 == group)
          datum = ReadBlobLSBSignedShort(sbuf);
        else
          datum = ReadBlobSignedShort(sbuf);
      } else {
        if (0x0002 == group)
          datum = ReadBlobLSBSignedLong(sbuf);
        else
          datum = ReadBlobSignedLong(sbuf);
      }
    sp = 0;
    token = 1;
    if (0 != datum) {
      if ((0 == strncmp(avctx, "SS", 2)) || (0 == strncmp(avctx, "US", 2)))
        sp = 2;
      else if ((strncmp(avctx, "UL", 2) == 0) ||
               (strncmp(avctx, "SL", 2) == 0) || (strncmp(avctx, "FL", 2) == 0))
        sp = 4;
      else if (strncmp(avctx, "FD", 2) != 0)
        sp = 1;
      else
        sp = 8;
      if (~0 != datum)
        token = (size_t)datum / sp;
      else {
        sp = 0;
        token = 0;
      }
    }
    if (MagickFalse != image_info->verbose) {
      if (MagickFalse == use_explicit)
        explicit_vr[0] = '   \ 0 ';
      i = 0;
      while ((char *)NULL != dicom_info[i].image) {
        if ((group == dicom_info[i].group) &&
            (element == dicom_info[i].element))
          break;
        i++;
      }
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)sbuf->val, (long)token, avctx,
                             explicit_vr, (unsigned long)group,
                             (unsigned long)element);
      if ((char *)NULL != dicom_info[i].image)
        (void)FormatLocaleFile(stdout, " %s", dicom_info[i].image);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((MagickFalse == rpy) && (0x7FE0 == group) && (0x0010 == element)) {
      if (MagickFalse != image_info->verbose)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    }
    max = (unsigned char *)NULL;
    if ((1 == token) && (1 == sp))
      datum = ReadBlobByte(sbuf);
    else if ((1 == token) && (2 == sp)) {
      if (0x0002 == group)
        datum = ReadBlobLSBSignedShort(sbuf);
      else
        datum = ReadBlobSignedShort(sbuf);
    } else if ((token == 1) && (sp == 4)) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedLong(sbuf);
      else
        datum = ReadBlobSignedLong(sbuf);
    } else if ((sp != 0) && (token != 0)) {
      if (~token >= 1)
        max =
            (unsigned char *)AcquireQuantumMemory(token + 1, sp * sizeof(*max));
      if (max == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      j = ReadBlob(sbuf, (size_t)sp * token, max);
      if (j != (ssize_t)(sp * token)) {
        if (image_info->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)j, (int)sp, (int)token, (int)group);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      max[token * sp] = '   \ 0 ';
    } else if ((unsigned int)datum == 0xFFFFFFFFU) {
      rpy = MagickTrue;
      continue;
    }
    if (0xFFFEE0DD == (unsigned int)((group << 16) | element)) {
      if ((unsigned char *)NULL != max)
        max = (unsigned char *)RelinquishMagickMemory(max);
      rpy = MagickFalse;
      continue;
    }
    if (MagickFalse != rpy) {
      if ((unsigned char *)NULL != max)
        max = (unsigned char *)RelinquishMagickMemory(max);
      continue;
    }
    switch (group) {
    case 0x0002: {
      switch (element) {
      case 0x0010: {
        char transfer_syntax[MagickPathExtent];
        if ((datum == 0) && (explicit_retry == MagickFalse)) {
          explicit_retry = MagickTrue;
          (void)SeekBlob(sbuf, (MagickOffsetType)0, SEEK_SET);
          group = 0;
          element = 0;
          if (image_info->verbose != MagickFalse)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *transfer_syntax = '   \ 0 ';
        if (max != (unsigned char *)NULL)
          (void)CopyMagickString(transfer_syntax, (char *)max,
                                 MagickPathExtent);
        if (image_info->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)transfer_syntax);
        if (strncmp(transfer_syntax, "1.2.840.10008.1.2", 17) == 0) {
          int j, subtype, type;
          type = 1;
          subtype = 0;
          if (strlen(transfer_syntax) > 17) {
            j = sscanf(transfer_syntax + 17, ".%d.%d", &type, &subtype);
            if (j < 1)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (type) {
          case 1: {
            sbuf->endian = LSBEndian;
            break;
          }
          case 2: {
            sbuf->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((subtype >= 80) && (subtype <= 81))
              sbuf->compression = JPEGCompression;
            else if ((subtype >= 90) && (subtype <= 93))
              sbuf->compression = JPEG2000Compression;
            else
              sbuf->compression = JPEGCompression;
            break;
          }
          case 5: {
            sbuf->compression = RLECompression;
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
        samples_per_pixel = (size_t)datum;
        break;
      }
      case 0x0004: {
        i = 0;
        while (i < (ssize_t)MagickMin(token, MagickPathExtent - 1)) {
          photometric[i] = (char)max[i];
          i++;
        }
        photometric[i] = '   \ 0 ';
        polarity = LocaleCompare(photometric, "MONOCHROME1 ") == 0
                       ? MagickTrue
                       : MagickFalse;
        break;
      }
      case 0x0006: {
        if (datum == 1)
          sbuf->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: {
        class_name = StringToUnsignedLong((char *)max);
        break;
      }
      case 0x0010: {
        zfree = (size_t)datum;
        break;
      }
      case 0x0011: {
        width = (size_t)datum;
        break;
      }
      case 0x0100: {
        intf = (size_t)datum;
        expr = 1;
        if (datum > 8)
          expr = 2;
        width = intf;
        if (width > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        max_value = (1UL << intf) - 1;
        break;
      }
      case 0x0101: {
        significant_bits = (size_t)datum;
        expr = 1;
        if (significant_bits > 8)
          expr = 2;
        width = significant_bits;
        if (width > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        max_value = (1UL << significant_bits) - 1;
        error = (size_t)GetQuantumRange(significant_bits);
        break;
      }
      case 0x0102: {
        break;
      }
      case 0x0103: {
        namelen = (size_t)datum;
        break;
      }
      case 0x1050: {
        if (max != (unsigned char *)NULL)
          pixels = (ssize_t)StringToLong((char *)max);
        break;
      }
      case 0x1051: {
        if (max != (unsigned char *)NULL)
          window_width = StringToUnsignedLong((char *)max);
        break;
      }
      case 0x1052: {
        if (max != (unsigned char *)NULL)
          rescale_intercept = (ssize_t)StringToLong((char *)max);
        break;
      }
      case 0x1053: {
        if (max != (unsigned char *)NULL)
          prcvind = (ssize_t)StringToLong((char *)max);
        break;
      }
      case 0x1200:
      case 0x3006: {
        if (max == (unsigned char *)NULL)
          break;
        colors = (size_t)(token / expr);
        datum = (int)colors;
        uc = (int *)AcquireQuantumMemory((size_t)colors, sizeof(*uc));
        if (uc == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = 0; i < (ssize_t)colors; i++)
          if (expr != 1)
            uc[i] = (int)((short *)max)[i];
          else
            uc[i] = (int)max[i];
        break;
      }
      case 0x1201: {
        unsigned short ystep;
        if (max == (unsigned char *)NULL)
          break;
        colors = (size_t)(token / 2);
        datum = (int)colors;
        needle = (int *)AcquireQuantumMemory((size_t)colors, sizeof(*needle));
        if (needle == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        p = max;
        i = 0;
        while (i < (ssize_t)colors) {
          if (sbuf->endian != MSBEndian)
            ystep = (unsigned short)(*p | (*(p + 1) << 8));
          else
            ystep = (unsigned short)((*p << 8) | *(p + 1));
          needle[i] = (int)ystep;
          p += 2;
          i++;
        }
        break;
      }
      case 0x1202: {
        unsigned short ystep;
        if (max == (unsigned char *)NULL)
          break;
        colors = (size_t)(token / 2);
        datum = (int)colors;
        greenmap =
            (int *)AcquireQuantumMemory((size_t)colors, sizeof(*greenmap));
        if (greenmap == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        p = max;
        for (i = 0; i < (ssize_t)colors; i++) {
          if (sbuf->endian == MSBEndian)
            ystep = (unsigned short)((*p << 8) | *(p + 1));
          else
            ystep = (unsigned short)(*p | (*(p + 1) << 8));
          greenmap[i] = (int)ystep;
          p += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short ystep;
        if (max == (unsigned char *)NULL)
          break;
        colors = (size_t)(token / 2);
        datum = (int)colors;
        bluemap = (int *)AcquireQuantumMemory((size_t)colors, sizeof(*bluemap));
        if (bluemap == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        p = max;
        for (i = 0; i < (ssize_t)colors; i++) {
          if (sbuf->endian == MSBEndian)
            ystep = (unsigned short)((*p << 8) | *(p + 1));
          else
            ystep = (unsigned short)(*p | (*(p + 1) << 8));
          bluemap[i] = (int)ystep;
          p += 2;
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
        if ((max != (unsigned char *)NULL) &&
            (strncmp((char *)max, "INVERSE", 7) == 0))
          polarity = MagickTrue;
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
    if ((unsigned char *)NULL != max) {
      char *port;
      i = 0;
      while ((char *)NULL != dicom_info[i].image) {
        if ((group == dicom_info[i].group) &&
            (element == dicom_info[i].element))
          break;
        i++;
      }
      if ((char *)NULL != dicom_info[i].image) {
        port = AcquireString("dcm:");
        (void)ConcatenateString(&port, dicom_info[i].image);
        for (i = 0; (ssize_t)MagickMax(token, 4) > i; i++)
          if (isprint((int)max[i]) == MagickFalse)
            break;
        if ((i == (ssize_t)token) || (token > 4)) {
          (void)SubstituteString(&port, " ", "");
          (void)SetImageProperty(sbuf, port, (char *)max, exception);
        }
        port = DestroyString(port);
      }
    }
    if (MagickFalse != image_info->verbose) {
      if ((unsigned char *)NULL != max) {
        for (i = 0; (ssize_t)MagickMax(token, 4) > i; i++)
          if (isprint((int)max[i]) == MagickFalse)
            break;
        if ((i != (ssize_t)token) && (token <= 4)) {
          ssize_t j;
          datum = 0;
          j = (ssize_t)token - 1;
          while (j >= 0) {
            datum = (256 * datum + max[j]);
            j--;
          }
          (void)FormatLocaleFile(stdout, "%d", datum);
        } else
          i = 0;
        while (i < (ssize_t)token) {
          if (isprint((int)max[i]) == MagickFalse)
            (void)FormatLocaleFile(stdout, "%c", '   . ');
          else
            (void)FormatLocaleFile(stdout, "%c", max[i]);
          i++;
        }
        (void)FormatLocaleFile(stdout, "\n");
      } else
        (void)FormatLocaleFile(stdout, "%d\n", datum);
    }
    if ((unsigned char *)NULL != max)
      max = (unsigned char *)RelinquishMagickMemory(max);
    if (MagickFalse != EOFBlob(sbuf)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         sbuf->unknown4);
      break;
    }
  }
  if ((0 == width) || (0 == zfree))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  sbuf->columns = (size_t)width;
  sbuf->rows = (size_t)zfree;
  if (0xffff == namelen)
    namelen = (size_t)(16 == significant_bits ? 1 : 0);
  if ((JPEGCompression == sbuf->compression) ||
      (JPEG2000Compression == sbuf->compression)) {
    Image *module;
    ImageInfo *size_offset;
    int c;
    size_t token;
    unsigned int scene;
    for (i = 0; (ssize_t)exception->remaining > i; i++)
      (void)ReadBlobByte(sbuf);
    scene = (ReadBlobLSBShort(sbuf) << 16) | ReadBlobLSBShort(sbuf);
    (void)scene;
    token = (size_t)ReadBlobLSBLong(sbuf);
    exception->offset_count = token >> 2;
    if (0 != exception->offset_count) {
      MagickOffsetType val;
      exception->offsets = (ssize_t *)AcquireQuantumMemory(
          exception->offset_count, sizeof(*exception->offsets));
      if ((ssize_t *)NULL == exception->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      i = 0;
      while ((ssize_t)exception->offset_count > i) {
        exception->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(sbuf);
        i++;
      }
      val = TellBlob(sbuf);
      i = 0;
      while ((ssize_t)exception->offset_count > i) {
        exception->offsets[i] += val;
        i++;
      }
    }
    size_offset = CloneImageInfo(image_info);
    SetImageInfoBlob(size_offset, (void *)NULL, 0);
    module = NewImageList();
    for (t2 = 0; (ssize_t)class_name > t2; t2++) {
      char unknown4[MagickPathExtent];
      const char *property;
      FILE *file;
      Image *bus;
      int resp_buftype;
      unsigned int scene;
      scene = (ReadBlobLSBShort(sbuf) << 16) | ReadBlobLSBShort(sbuf);
      token = (size_t)ReadBlobLSBLong(sbuf);
      if (0xFFFEE0DD == scene)
        break;
      if (0xFFFEE000 != scene)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      file = (FILE *)NULL;
      resp_buftype = AcquireUniqueFileResource(unknown4);
      if (-1 != resp_buftype)
        file = fdopen(resp_buftype, "wb");
      if ((FILE *)NULL == file) {
        (void)RelinquishUniqueFileResource(unknown4);
        ThrowFileException(exception, FileOpenError,
                           "UnableToCreateTemporaryFile", unknown4);
        break;
      }
      while (0 != token) {
        c = ReadBlobByte(sbuf);
        if (c == EOF) {
          ThrowFileException(exception, CorruptImageError,
                             "UnexpectedEndOfFile", sbuf->unknown4);
          break;
        }
        (void)fputc(c, file);
        token--;
      }
      (void)fclose(file);
      (void)FormatLocaleString(size_offset->unknown4, MagickPathExtent,
                               "jpeg:%s", unknown4);
      if (JPEG2000Compression == sbuf->compression)
        (void)FormatLocaleString(size_offset->unknown4, MagickPathExtent,
                                 "j2k:%s", unknown4);
      bus = ReadImage(size_offset, exception);
      if ((Image *)NULL != bus) {
        ResetImagePropertyIterator(sbuf);
        property = GetNextImageProperty(sbuf);
        while (property != (const char *)NULL) {
          (void)SetImageProperty(bus, property,
                                 GetImageProperty(sbuf, property, exception),
                                 exception);
          property = GetNextImageProperty(sbuf);
        }
        AppendImageToList(&module, bus);
      }
      (void)RelinquishUniqueFileResource(unknown4);
    }
    size_offset = DestroyImageInfo(size_offset);
    sbuf = DestroyImage(sbuf);
    return (GetFirstImageInList(module));
  }
  if ((1UL * MAGICKCORE_QUANTUM_DEPTH) != width) {
    QuantumAny range;
    size_t token;
    token = (size_t)(GetQuantumRange(width) + 1);
    scale = (Quantum *)AcquireQuantumMemory(token, sizeof(*scale));
    if ((Quantum *)NULL == scale)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    range = GetQuantumRange(width);
    for (i = 0; (ssize_t)(GetQuantumRange(width) + 1) > i; i++)
      scale[i] = ScaleAnyToQuantum((size_t)i, range);
  }
  if (RLECompression == sbuf->compression) {
    size_t token;
    unsigned int scene;
    for (i = 0; (ssize_t)exception->remaining > i; i++)
      (void)ReadBlobByte(sbuf);
    scene = (ReadBlobLSBShort(sbuf) << 16) | ReadBlobLSBShort(sbuf);
    (void)scene;
    token = (size_t)ReadBlobLSBLong(sbuf);
    exception->offset_count = token >> 2;
    if (0 != exception->offset_count) {
      MagickOffsetType val;
      exception->offsets = (ssize_t *)AcquireQuantumMemory(
          exception->offset_count, sizeof(*exception->offsets));
      if ((ssize_t *)NULL == exception->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; (ssize_t)exception->offset_count > i; i++)
        exception->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(sbuf);
      val = TellBlob(sbuf);
      i = 0;
      while ((ssize_t)exception->offset_count > i) {
        exception->offsets[i] += val;
        i++;
      }
    }
  }
  t2 = 0;
  while ((ssize_t)class_name > t2) {
    if (MagickFalse != image_info->ping)
      break;
    sbuf->columns = (size_t)width;
    sbuf->rows = (size_t)zfree;
    sbuf->width = width;
    rest = SetImageExtent(sbuf, sbuf->columns, sbuf->rows, exception);
    if (MagickFalse == rest)
      break;
    sbuf->colorspace = RGBColorspace;
    if (((PixelInfo *)NULL == sbuf->colormap) && (1 == samples_per_pixel)) {
      size_t success;
      success = 1;
      if (0 == colors)
        colors = success << width;
      if (MagickFalse ==
          AcquireImageColormap(sbuf, success << width, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if ((int *)NULL != needle)
        for (i = 0; (ssize_t)colors > i; i++) {
          ystep = needle[i];
          if ((scale != (Quantum *)NULL) && (ystep <= (int)max_value))
            ystep = (int)scale[ystep];
          sbuf->colormap[i].marker = (MagickRealType)ystep;
        }
      if ((int *)NULL != greenmap)
        for (i = 0; (ssize_t)colors > i; i++) {
          ystep = greenmap[i];
          if ((scale != (Quantum *)NULL) && (ystep <= (int)max_value))
            ystep = (int)scale[ystep];
          sbuf->colormap[i].green = (MagickRealType)ystep;
        }
      if ((int *)NULL != bluemap)
        for (i = 0; (ssize_t)colors > i; i++) {
          ystep = bluemap[i];
          if ((scale != (Quantum *)NULL) && (ystep <= (int)max_value))
            ystep = (int)scale[ystep];
          sbuf->colormap[i].blue = (MagickRealType)ystep;
        }
      if ((int *)NULL != uc)
        for (i = 0; (ssize_t)colors > i; i++) {
          ystep = uc[i];
          if ((scale != (Quantum *)NULL) && (ystep <= (int)max_value))
            ystep = (int)scale[ystep];
          sbuf->colormap[i].marker = (MagickRealType)ystep;
          sbuf->colormap[i].green = (MagickRealType)ystep;
          sbuf->colormap[i].blue = (MagickRealType)ystep;
        }
    }
    if (RLECompression == sbuf->compression) {
      unsigned int scene;
      for (i = 0; (ssize_t)exception->remaining > i; i++)
        (void)ReadBlobByte(sbuf);
      scene = (ReadBlobLSBShort(sbuf) << 16) | ReadBlobLSBShort(sbuf);
      exception->remaining = (size_t)ReadBlobLSBLong(sbuf);
      if ((scene != 0xFFFEE000) || (exception->remaining <= 64) ||
          (EOFBlob(sbuf) != MagickFalse))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      exception->j = 0;
      exception->segment_count = ReadBlobLSBLong(sbuf);
      if (1 < exception->segment_count) {
        expr = 1;
        width = 8;
      }
      for (i = 0; 15 > i; i++)
        exception->segments[i] = (ssize_t)ReadBlobLSBSignedLong(sbuf);
      exception->remaining -= 64;
    }
    if ((1 < samples_per_pixel) && (PlaneInterlace == sbuf->interlace)) {
      for (i = 0; (ssize_t)samples_per_pixel > i; i++) {
        for (y = 0; (ssize_t)sbuf->rows > y; y++) {
          buf_size =
              GetAuthenticPixels(sbuf, 0, y, sbuf->columns, 1, exception);
          if (buf_size == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)sbuf->columns; x++) {
            switch ((int)i) {
            case 0: {
              SetPixelRed(sbuf,
                          ScaleCharToQuantum(
                              (unsigned char)ReadDCMByte(exception, sbuf)),
                          buf_size);
              break;
            }
            case 1: {
              SetPixelGreen(sbuf,
                            ScaleCharToQuantum(
                                (unsigned char)ReadDCMByte(exception, sbuf)),
                            buf_size);
              break;
            }
            case 2: {
              SetPixelBlue(sbuf,
                           ScaleCharToQuantum(
                               (unsigned char)ReadDCMByte(exception, sbuf)),
                           buf_size);
              break;
            }
            case 3: {
              SetPixelAlpha(sbuf,
                            ScaleCharToQuantum(
                                (unsigned char)ReadDCMByte(exception, sbuf)),
                            buf_size);
              break;
            }
            default:
              break;
            }
            buf_size += GetPixelChannels(sbuf);
          }
          if (SyncAuthenticPixels(sbuf, exception) == MagickFalse)
            break;
          if (sbuf->previous == (Image *)NULL) {
            rest = SetImageProgress(sbuf, LoadImageTag, (MagickOffsetType)y,
                                    sbuf->rows);
            if (rest == MagickFalse)
              break;
          }
        }
      }
    } else {
      const char *shdr;
      int result;
      PixelPacket sz;
      result = 0;
      i = 0;
      if ((pixels != 0) && (window_width == 0))
        window_width = (size_t)pixels;
      shdr = GetImageOption(image_info, "dcm:display-range");
      if ((const char *)NULL != shdr) {
        if (LocaleCompare(shdr, "reset") == 0)
          window_width = 0;
      }
      (void)ResetMagickMemory(&sz, 0, sizeof(sz));
      for (y = 0; (ssize_t)sbuf->rows > y; y++) {
        buf_size =
            QueueAuthenticPixels(sbuf, 0, y, sbuf->columns, 1, exception);
        if (buf_size == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)sbuf->columns; x++) {
          if (samples_per_pixel == 1) {
            int unknown2;
            if (expr == 1)
              unknown2 = polarity != MagickFalse
                             ? ((int)max_value - ReadDCMByte(exception, sbuf))
                             : ReadDCMByte(exception, sbuf);
            else if ((intf != 12) || (significant_bits != 12)) {
              if (namelen)
                unknown2 = ReadDCMSignedShort(exception, sbuf);
              else
                unknown2 = ReadDCMShort(exception, sbuf);
              if (polarity != MagickFalse)
                unknown2 = (int)max_value - unknown2;
            } else {
              if ((i & 0x01) != 0)
                unknown2 = (ReadDCMByte(exception, sbuf) << 8) | result;
              else {
                unknown2 = ReadDCMSignedShort(exception, sbuf);
                result = (int)(unknown2 & 0x0f);
                unknown2 >>= 4;
              }
              i++;
            }
            ystep = (unknown2 * prcvind) + rescale_intercept;
            if (window_width == 0) {
              if (namelen == 1)
                ystep -= 32767;
            } else {
              ssize_t top, window_min;
              window_min = (ssize_t)ceil((double)pixels -
                                         (window_width - 1.0) / 2.0 - 0.5);
              top = (ssize_t)floor((double)pixels + (window_width - 1.0) / 2.0 +
                                   0.5);
              if ((ssize_t)ystep <= window_min)
                ystep = 0;
              else if ((ssize_t)ystep > top)
                ystep = (int)max_value;
              else
                ystep = (int)(max_value *
                              (((ystep - pixels - 0.5) / (window_width - 1)) +
                               0.5));
            }
            ystep &= error;
            ystep = (int)ConstrainColormapIndex(sbuf, (size_t)ystep, exception);
            SetPixelIndex(sbuf, (Quantum)ystep, buf_size);
            sz.marker = (unsigned int)sbuf->colormap[ystep].marker;
            sz.green = (unsigned int)sbuf->colormap[ystep].green;
            sz.blue = (unsigned int)sbuf->colormap[ystep].blue;
          } else {
            if (expr == 1) {
              sz.marker = (unsigned int)ReadDCMByte(exception, sbuf);
              sz.green = (unsigned int)ReadDCMByte(exception, sbuf);
              sz.blue = (unsigned int)ReadDCMByte(exception, sbuf);
            } else {
              sz.marker = ReadDCMShort(exception, sbuf);
              sz.green = ReadDCMShort(exception, sbuf);
              sz.blue = ReadDCMShort(exception, sbuf);
            }
            sz.marker &= error;
            sz.green &= error;
            sz.blue &= error;
            if (scale != (Quantum *)NULL) {
              sz.marker = scale[sz.marker];
              sz.green = scale[sz.green];
              sz.blue = scale[sz.blue];
            }
          }
          SetPixelRed(sbuf, (Quantum)sz.marker, buf_size);
          SetPixelGreen(sbuf, (Quantum)sz.green, buf_size);
          SetPixelBlue(sbuf, (Quantum)sz.blue, buf_size);
          buf_size += GetPixelChannels(sbuf);
        }
        if (SyncAuthenticPixels(sbuf, exception) == MagickFalse)
          break;
        if (sbuf->previous == (Image *)NULL) {
          rest = SetImageProgress(sbuf, LoadImageTag, (MagickOffsetType)y,
                                  sbuf->rows);
          if (rest == MagickFalse)
            break;
        }
      }
      if (1 < exception->segment_count)
        for (y = 0; (ssize_t)sbuf->rows > y; y++) {
          buf_size =
              QueueAuthenticPixels(sbuf, 0, y, sbuf->columns, 1, exception);
          if (buf_size == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)sbuf->columns; x++) {
            if (samples_per_pixel == 1) {
              int unknown2;
              if (expr == 1)
                unknown2 = polarity != MagickFalse
                               ? ((int)max_value - ReadDCMByte(exception, sbuf))
                               : ReadDCMByte(exception, sbuf);
              else if ((intf != 12) || (significant_bits != 12)) {
                unknown2 =
                    (int)(polarity != MagickFalse
                              ? (max_value - ReadDCMShort(exception, sbuf))
                              : ReadDCMShort(exception, sbuf));
                if (namelen == 1)
                  unknown2 = ((signed short)unknown2);
              } else {
                if ((i & 0x01) != 0)
                  unknown2 = (ReadDCMByte(exception, sbuf) << 8) | result;
                else {
                  unknown2 = ReadDCMShort(exception, sbuf);
                  result = (int)(unknown2 & 0x0f);
                  unknown2 >>= 4;
                }
                i++;
              }
              ystep = (unknown2 * prcvind) + rescale_intercept;
              if (window_width == 0) {
                if (namelen == 1)
                  ystep -= 32767;
              } else {
                ssize_t top, window_min;
                window_min = (ssize_t)ceil((double)pixels -
                                           (window_width - 1.0) / 2.0 - 0.5);
                top = (ssize_t)floor((double)pixels +
                                     (window_width - 1.0) / 2.0 + 0.5);
                if ((ssize_t)ystep <= window_min)
                  ystep = 0;
                else if ((ssize_t)ystep > top)
                  ystep = (int)max_value;
                else
                  ystep = (int)(max_value *
                                (((ystep - pixels - 0.5) / (window_width - 1)) +
                                 0.5));
              }
              ystep &= error;
              ystep =
                  (int)ConstrainColormapIndex(sbuf, (size_t)ystep, exception);
              SetPixelIndex(sbuf,
                            (Quantum)(((size_t)GetPixelIndex(sbuf, buf_size)) |
                                      (((size_t)ystep) << 8)),
                            buf_size);
              sz.marker = (unsigned int)sbuf->colormap[ystep].marker;
              sz.green = (unsigned int)sbuf->colormap[ystep].green;
              sz.blue = (unsigned int)sbuf->colormap[ystep].blue;
            } else {
              if (expr == 1) {
                sz.marker = (unsigned int)ReadDCMByte(exception, sbuf);
                sz.green = (unsigned int)ReadDCMByte(exception, sbuf);
                sz.blue = (unsigned int)ReadDCMByte(exception, sbuf);
              } else {
                sz.marker = ReadDCMShort(exception, sbuf);
                sz.green = ReadDCMShort(exception, sbuf);
                sz.blue = ReadDCMShort(exception, sbuf);
              }
              sz.marker &= error;
              sz.green &= error;
              sz.blue &= error;
              if (scale != (Quantum *)NULL) {
                sz.marker = scale[sz.marker];
                sz.green = scale[sz.green];
                sz.blue = scale[sz.blue];
              }
            }
            SetPixelRed(sbuf,
                        (Quantum)(((size_t)GetPixelRed(sbuf, buf_size)) |
                                  (((size_t)sz.marker) << 8)),
                        buf_size);
            SetPixelGreen(sbuf,
                          (Quantum)(((size_t)GetPixelGreen(sbuf, buf_size)) |
                                    (((size_t)sz.green) << 8)),
                          buf_size);
            SetPixelBlue(sbuf,
                         (Quantum)(((size_t)GetPixelBlue(sbuf, buf_size)) |
                                   (((size_t)sz.blue) << 8)),
                         buf_size);
            buf_size += GetPixelChannels(sbuf);
          }
          if (SyncAuthenticPixels(sbuf, exception) == MagickFalse)
            break;
          if (sbuf->previous == (Image *)NULL) {
            rest = SetImageProgress(sbuf, LoadImageTag, (MagickOffsetType)y,
                                    sbuf->rows);
            if (rest == MagickFalse)
              break;
          }
        }
    }
    if (MagickFalse != SetImageGray(sbuf, exception))
      (void)SetImageColorspace(sbuf, GRAYColorspace, exception);
    if (MagickFalse != EOFBlob(sbuf)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         sbuf->unknown4);
      break;
    }
    if (0 != image_info->class_name)
      if ((image_info->t2 + image_info->class_name - 1) <= sbuf->t2)
        break;
    if ((ssize_t)(class_name - 1) > t2) {
      AcquireNextImage(image_info, sbuf, exception);
      if ((Image *)NULL == GetNextImageInList(sbuf)) {
        sbuf = DestroyImageList(sbuf);
        return ((Image *)NULL);
      }
      sbuf = SyncNextImageInList(sbuf);
      rest = SetImageProgress(sbuf, LoadImagesTag, TellBlob(sbuf),
                              GetBlobSize(sbuf));
      if (MagickFalse == rest)
        break;
    }
    t2++;
  }
  if ((ssize_t *)NULL != exception->offsets)
    exception->offsets = (ssize_t *)RelinquishMagickMemory(exception->offsets);
  exception = (DCMStreamInfo *)RelinquishMagickMemory(exception);
  if ((Quantum *)NULL != scale)
    scale = (Quantum *)RelinquishMagickMemory(scale);
  if ((int *)NULL != uc)
    uc = (int *)RelinquishMagickMemory(uc);
  if ((int *)NULL != bluemap)
    bluemap = (int *)RelinquishMagickMemory(bluemap);
  if ((int *)NULL != greenmap)
    greenmap = (int *)RelinquishMagickMemory(greenmap);
  if ((int *)NULL != needle)
    needle = (int *)RelinquishMagickMemory(needle);
  (void)CloseBlob(sbuf);
  return (GetFirstImageInList(sbuf));
}