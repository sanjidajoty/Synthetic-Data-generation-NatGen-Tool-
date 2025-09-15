static Image *ReadDCMImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  char explicit_vr[MagickPathExtent], implicit_vr[MagickPathExtent],
      magick[MagickPathExtent], photometric[MagickPathExtent];
  DCMStreamInfo *stream_info;
  Image *image;
  int *bluemap, datum, *greenmap, *graymap, index, *redmap;
  MagickBooleanType explicit_file, explicit_retry, polarity, sequence,
      use_explicit;
  MagickOffsetType offset;
  Quantum *scale;
  register ssize_t i, x;
  register Quantum *q;
  register unsigned char *p;
  size_t bits_allocated, bytes_per_pixel, colors, depth, height, length, mask,
      max_value, number_scenes, quantum, samples_per_pixel, signed_data,
      significant_bits, status, width, window_width;
  ssize_t count, rescale_intercept, rescale_slope, scene, window_center, y;
  unsigned char *data;
  unsigned short group, element; /*
Open image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  image = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  image->depth = 8UL;
  image->endian = LSBEndian; /*
Read DCM preamble.
*/
  stream_info = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*stream_info));
  if ((DCMStreamInfo *)NULL == stream_info)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(stream_info, 0, sizeof(*stream_info));
  count = ReadBlob(image, 128, (unsigned char *)magick);
  if (128 != count)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  count = ReadBlob(image, 4, (unsigned char *)magick);
  if ((4 != count) || (0 != LocaleNCompare(magick, "DICM", 4))) {
    offset = SeekBlob(image, 0L, SEEK_SET);
    if (0 > offset)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  } /*
Read DCM Medical image.
*/
  (void)CopyMagickString(photometric, "MONOCHROME1 ", MagickPathExtent);
  bits_allocated = 8;
  bytes_per_pixel = 1;
  polarity = MagickFalse;
  data = (unsigned char *)NULL;
  depth = 8;
  element = 0;
  explicit_vr[2] = '   \ 0 ';
  explicit_file = MagickFalse;
  colors = 0;
  redmap = (int *)NULL;
  greenmap = (int *)NULL;
  bluemap = (int *)NULL;
  graymap = (int *)NULL;
  height = 0;
  max_value = 255UL;
  mask = 0xffff;
  number_scenes = 1;
  rescale_intercept = 0;
  rescale_slope = 1;
  samples_per_pixel = 1;
  scale = (Quantum *)NULL;
  sequence = MagickFalse;
  signed_data = (~0UL);
  significant_bits = 0;
  use_explicit = MagickFalse;
  explicit_retry = MagickFalse;
  width = 0;
  window_center = 0;
  window_width = 0;
  for (group = 0; (0x7FE0 != group) || (0x0010 != element) ||
                  (MagickFalse != sequence);) { /*
Read a group.
*/
    image->offset = (ssize_t)TellBlob(image);
    group = ReadBlobLSBShort(image);
    element = ReadBlobLSBShort(image);
    if ((0x0002 != group) && (MSBEndian == image->endian)) {
      group = (unsigned short)((group << 8) | ((group >> 8) & 0xFF));
      element = (unsigned short)((element << 8) | ((element >> 8) & 0xFF));
    }
    quantum = 0; /*
Find corresponding VR for this group and element.
*/
    for (i = 0; 0xffff > dicom_info[i].group; i++)
      if ((dicom_info[i].group == group) && (dicom_info[i].element == element))
        break;
    (void)CopyMagickString(implicit_vr, dicom_info[i].vr, MagickPathExtent);
    count = ReadBlob(image, 2, (unsigned char *)explicit_vr);
    if (2 != count)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader"); /*
Check for "explicitness", but meta-file headers always explicit.
*/
    if ((MagickFalse == explicit_file) && (0x0002 != group))
      explicit_file =
          (MagickFalse != isupper((unsigned char)*explicit_vr)) &&
                  (MagickFalse != isupper((unsigned char)*(explicit_vr + 1)))
              ? MagickTrue
              : MagickFalse;
    use_explicit = ((0x0002 == group) && (MagickFalse == explicit_retry)) ||
                           (MagickFalse != explicit_file)
                       ? MagickTrue
                       : MagickFalse;
    if ((MagickFalse != use_explicit) && (0 == strncmp(implicit_vr, "xs", 2)))
      (void)CopyMagickString(implicit_vr, explicit_vr, MagickPathExtent);
    if ((MagickFalse == use_explicit) || (0 == strncmp(implicit_vr, "!!", 2))) {
      offset = SeekBlob(image, (MagickOffsetType)-2, SEEK_CUR);
      if (0 > offset)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      quantum = 4;
    } else { /*
Assume explicit type.
*/
      quantum = 2;
      if ((0 == strncmp(explicit_vr, "OB", 2)) ||
          (0 == strncmp(explicit_vr, "UN", 2)) ||
          (0 == strncmp(explicit_vr, "OW", 2)) ||
          (0 == strncmp(explicit_vr, "SQ", 2))) {
        (void)ReadBlobLSBShort(image);
        quantum = 4;
      }
    }
    datum = 0;
    if (4 == quantum) {
      if (0x0002 == group)
        datum = ReadBlobLSBSignedLong(image);
      else
        datum = ReadBlobSignedLong(image);
    } else if (2 == quantum) {
      if (0x0002 == group)
        datum = ReadBlobLSBSignedShort(image);
      else
        datum = ReadBlobSignedShort(image);
    }
    quantum = 0;
    length = 1;
    if (0 != datum) {
      if ((0 == strncmp(implicit_vr, "SS", 2)) ||
          (0 == strncmp(implicit_vr, "US", 2)))
        quantum = 2;
      else if ((0 == strncmp(implicit_vr, "UL", 2)) ||
               (0 == strncmp(implicit_vr, "SL", 2)) ||
               (0 == strncmp(implicit_vr, "FL", 2)))
        quantum = 4;
      else if (0 != strncmp(implicit_vr, "FD", 2))
        quantum = 1;
      else
        quantum = 8;
      if (~0 != datum)
        length = (size_t)datum / quantum;
      else { /*
Sequence and item of undefined length.
*/
        quantum = 0;
        length = 0;
      }
    }
    if (MagickFalse != image_info->verbose) { /*
Display Dicom info.
*/
      if (MagickFalse == use_explicit)
        explicit_vr[0] = '   \ 0 ';
      for (i = 0; (char *)NULL != dicom_info[i].description; i++)
        if ((dicom_info[i].group == group) &&
            (dicom_info[i].element == element))
          break;
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)image->offset, (long)length,
                             implicit_vr, explicit_vr, (unsigned long)group,
                             (unsigned long)element);
      if ((char *)NULL != dicom_info[i].description)
        (void)FormatLocaleFile(stdout, " %s", dicom_info[i].description);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((MagickFalse == sequence) && (0x7FE0 == group) && (0x0010 == element)) {
      if (MagickFalse != image_info->verbose)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    } /*
Allocate space and read an array.
*/
    data = (unsigned char *)NULL;
    if ((1 == length) && (1 == quantum))
      datum = ReadBlobByte(image);
    else if ((1 == length) && (2 == quantum)) {
      if (0x0002 == group)
        datum = ReadBlobLSBSignedShort(image);
      else
        datum = ReadBlobSignedShort(image);
    } else if ((1 == length) && (4 == quantum)) {
      if (0x0002 == group)
        datum = ReadBlobLSBSignedLong(image);
      else
        datum = ReadBlobSignedLong(image);
    } else if ((0 != quantum) && (0 != length)) {
      if (1 <= ~length)
        data = (unsigned char *)AcquireQuantumMemory(length + 1,
                                                     quantum * sizeof(*data));
      if ((unsigned char *)NULL == data)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      count = ReadBlob(image, (size_t)quantum * length, data);
      if ((ssize_t)(quantum * length) != count) {
        if (MagickFalse != image_info->verbose)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)count, (int)quantum, (int)length,
                                 (int)group);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      data[length * quantum] = '   \ 0 ';
    } else if (0xFFFFFFFFU == (unsigned int)datum) {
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
        char transfer_syntax[MagickPathExtent]; /*
Transfer Syntax.
*/
        if ((0 == datum) && (MagickFalse == explicit_retry)) {
          explicit_retry = MagickTrue;
          (void)SeekBlob(image, (MagickOffsetType)0, SEEK_SET);
          group = 0;
          element = 0;
          if (MagickFalse != image_info->verbose)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *transfer_syntax = '   \ 0 ';
        if ((unsigned char *)NULL != data)
          (void)CopyMagickString(transfer_syntax, (char *)data,
                                 MagickPathExtent);
        if (MagickFalse != image_info->verbose)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)transfer_syntax);
        if (0 == strncmp(transfer_syntax, "1.2.840.10008.1.2", 17)) {
          int count, subtype, type;
          type = 1;
          subtype = 0;
          if (17 < strlen(transfer_syntax)) {
            count = sscanf(transfer_syntax + 17, ".%d.%d", &type, &subtype);
            if (1 > count)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (type) {
          case 1: {
            image->endian = LSBEndian;
            break;
          }
          case 2: {
            image->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((80 <= subtype) && (81 >= subtype))
              image->compression = JPEGCompression;
            else if ((90 <= subtype) && (93 >= subtype))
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
      case 0x0002: { /*
Samples per pixel.
*/
        samples_per_pixel = (size_t)datum;
        break;
      }
      case 0x0004: { /*
Photometric interpretation.
*/
        if ((unsigned char *)NULL == data)
          break;
        for (i = 0; (ssize_t)MagickMin(length, MagickPathExtent - 1) > i; i++)
          photometric[i] = (char)data[i];
        photometric[i] = '   \ 0 ';
        polarity = 0 == LocaleCompare(photometric, "MONOCHROME1 ")
                       ? MagickTrue
                       : MagickFalse;
        break;
      }
      case 0x0006: { /*
Planar configuration.
*/
        if (1 == datum)
          image->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: { /*
Number of frames.
*/
        if ((unsigned char *)NULL == data)
          break;
        number_scenes = StringToUnsignedLong((char *)data);
        break;
      }
      case 0x0010: { /*
Image rows.
*/
        height = (size_t)datum;
        break;
      }
      case 0x0011: { /*
Image columns.
*/
        width = (size_t)datum;
        break;
      }
      case 0x0100: { /*
Bits allocated.
*/
        bits_allocated = (size_t)datum;
        bytes_per_pixel = 1;
        if (8 < datum)
          bytes_per_pixel = 2;
        depth = bits_allocated;
        if (32 < depth)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        max_value = (1UL << bits_allocated) - 1;
        break;
      }
      case 0x0101: { /*
Bits stored.
*/
        significant_bits = (size_t)datum;
        bytes_per_pixel = 1;
        if (8 < significant_bits)
          bytes_per_pixel = 2;
        depth = significant_bits;
        if (32 < depth)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        max_value = (1UL << significant_bits) - 1;
        mask = (size_t)GetQuantumRange(significant_bits);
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
        signed_data = (size_t)datum;
        break;
      }
      case 0x1050: { /*
Visible pixel range: center.
*/
        if ((unsigned char *)NULL != data)
          window_center = (ssize_t)StringToLong((char *)data);
        break;
      }
      case 0x1051: { /*
Visible pixel range: width.
*/
        if ((unsigned char *)NULL != data)
          window_width = StringToUnsignedLong((char *)data);
        break;
      }
      case 0x1052: { /*
Rescale intercept
*/
        if ((unsigned char *)NULL != data)
          rescale_intercept = (ssize_t)StringToLong((char *)data);
        break;
      }
      case 0x1053: { /*
Rescale slope
*/
        if ((unsigned char *)NULL != data)
          rescale_slope = (ssize_t)StringToLong((char *)data);
        break;
      }
      case 0x1200:
      case 0x3006: { /*
Populate graymap.
*/
        if ((unsigned char *)NULL == data)
          break;
        colors = (size_t)(length / bytes_per_pixel);
        datum = (int)colors;
        graymap = (int *)AcquireQuantumMemory((size_t)colors, sizeof(*graymap));
        if ((int *)NULL == graymap)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = 0; (ssize_t)colors > i; i++)
          if (1 == bytes_per_pixel)
            graymap[i] = (int)data[i];
          else
            graymap[i] = (int)((short *)data)[i];
        break;
      }
      case 0x1201: {
        unsigned short index; /*
Populate redmap.
*/
        if ((unsigned char *)NULL == data)
          break;
        colors = (size_t)(length / 2);
        datum = (int)colors;
        redmap = (int *)AcquireQuantumMemory((size_t)colors, sizeof(*redmap));
        if ((int *)NULL == redmap)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        p = data;
        for (i = 0; (ssize_t)colors > i; i++) {
          if (MSBEndian == image->endian)
            index = (unsigned short)((*p << 8) | *(p + 1));
          else
            index = (unsigned short)(*p | (*(p + 1) << 8));
          redmap[i] = (int)index;
          p += 2;
        }
        break;
      }
      case 0x1202: {
        unsigned short index; /*
Populate greenmap.
*/
        if ((unsigned char *)NULL == data)
          break;
        colors = (size_t)(length / 2);
        datum = (int)colors;
        greenmap =
            (int *)AcquireQuantumMemory((size_t)colors, sizeof(*greenmap));
        if ((int *)NULL == greenmap)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        p = data;
        for (i = 0; (ssize_t)colors > i; i++) {
          if (MSBEndian == image->endian)
            index = (unsigned short)((*p << 8) | *(p + 1));
          else
            index = (unsigned short)(*p | (*(p + 1) << 8));
          greenmap[i] = (int)index;
          p += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short index; /*
Populate bluemap.
*/
        if ((unsigned char *)NULL == data)
          break;
        colors = (size_t)(length / 2);
        datum = (int)colors;
        bluemap = (int *)AcquireQuantumMemory((size_t)colors, sizeof(*bluemap));
        if ((int *)NULL == bluemap)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        p = data;
        for (i = 0; (ssize_t)colors > i; i++) {
          if (MSBEndian == image->endian)
            index = (unsigned short)((*p << 8) | *(p + 1));
          else
            index = (unsigned short)(*p | (*(p + 1) << 8));
          bluemap[i] = (int)index;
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
        if (((unsigned char *)NULL != data) &&
            (0 == strncmp((char *)data, "INVERSE", 7)))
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
    if ((unsigned char *)NULL != data) {
      char *attribute;
      for (i = 0; (char *)NULL != dicom_info[i].description; i++)
        if ((dicom_info[i].group == group) &&
            (dicom_info[i].element == element))
          break;
      if ((char *)NULL != dicom_info[i].description) {
        attribute = AcquireString("dcm:");
        (void)ConcatenateString(&attribute, dicom_info[i].description);
        for (i = 0; (ssize_t)MagickMax(length, 4) > i; i++)
          if (MagickFalse == isprint((int)data[i]))
            break;
        if (((ssize_t)length == i) || (4 < length)) {
          (void)SubstituteString(&attribute, " ", "");
          (void)SetImageProperty(image, attribute, (char *)data, exception);
        }
        attribute = DestroyString(attribute);
      }
    }
    if (MagickFalse != image_info->verbose) {
      if ((unsigned char *)NULL == data)
        (void)FormatLocaleFile(stdout, "%d\n", datum);
      else { /*
Display group data.
*/
        for (i = 0; (ssize_t)MagickMax(length, 4) > i; i++)
          if (MagickFalse == isprint((int)data[i]))
            break;
        if (((ssize_t)length != i) && (4 >= length)) {
          ssize_t j;
          datum = 0;
          for (j = (ssize_t)length - 1; 0 <= j; j--)
            datum = (256 * datum + data[j]);
          (void)FormatLocaleFile(stdout, "%d", datum);
        } else
          for (i = 0; (ssize_t)length > i; i++)
            if (MagickFalse != isprint((int)data[i]))
              (void)FormatLocaleFile(stdout, "%c", data[i]);
            else
              (void)FormatLocaleFile(stdout, "%c", '   . ');
        (void)FormatLocaleFile(stdout, "\n");
      }
    }
    if ((unsigned char *)NULL != data)
      data = (unsigned char *)RelinquishMagickMemory(data);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
  }
  if ((0 == width) || (0 == height))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  image->columns = (size_t)width;
  image->rows = (size_t)height;
  if (0xffff == signed_data)
    signed_data = (size_t)(16 == significant_bits ? 1 : 0);
  if ((JPEGCompression == image->compression) ||
      (JPEG2000Compression == image->compression)) {
    Image *images;
    ImageInfo *read_info;
    int c;
    size_t length;
    unsigned int tag; /*
Read offset table.
*/
    for (i = 0; (ssize_t)stream_info->remaining > i; i++)
      (void)ReadBlobByte(image);
    tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
    (void)tag;
    length = (size_t)ReadBlobLSBLong(image);
    stream_info->offset_count = length >> 2;
    if (0 != stream_info->offset_count) {
      MagickOffsetType offset;
      stream_info->offsets = (ssize_t *)AcquireQuantumMemory(
          stream_info->offset_count, sizeof(*stream_info->offsets));
      if ((ssize_t *)NULL == stream_info->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; (ssize_t)stream_info->offset_count > i; i++)
        stream_info->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(image);
      offset = TellBlob(image);
      for (i = 0; (ssize_t)stream_info->offset_count > i; i++)
        stream_info->offsets[i] += offset;
    } /*
Handle non-native image formats.
*/
    read_info = CloneImageInfo(image_info);
    SetImageInfoBlob(read_info, (void *)NULL, 0);
    images = NewImageList();
    for (scene = 0; (ssize_t)number_scenes > scene; scene++) {
      char filename[MagickPathExtent];
      const char *property;
      FILE *file;
      Image *jpeg_image;
      int unique_file;
      unsigned int tag;
      tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
      length = (size_t)ReadBlobLSBLong(image);
      if (0xFFFEE0DD == tag)
        break; /* sequence delimiter tag */
      if (0xFFFEE000 != tag)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      file = (FILE *)NULL;
      unique_file = AcquireUniqueFileResource(filename);
      if (-1 != unique_file)
        file = fdopen(unique_file, "wb");
      if ((FILE *)NULL == file) {
        (void)RelinquishUniqueFileResource(filename);
        ThrowFileException(exception, FileOpenError,
                           "UnableToCreateTemporaryFile", filename);
        break;
      }
      for (; 0 != length; length--) {
        c = ReadBlobByte(image);
        if (EOF == c) {
          ThrowFileException(exception, CorruptImageError,
                             "UnexpectedEndOfFile", image->filename);
          break;
        }
        (void)fputc(c, file);
      }
      (void)fclose(file);
      (void)FormatLocaleString(read_info->filename, MagickPathExtent, "jpeg:%s",
                               filename);
      if (JPEG2000Compression == image->compression)
        (void)FormatLocaleString(read_info->filename, MagickPathExtent,
                                 "j2k:%s", filename);
      jpeg_image = ReadImage(read_info, exception);
      if ((Image *)NULL != jpeg_image) {
        ResetImagePropertyIterator(image);
        property = GetNextImageProperty(image);
        while ((const char *)NULL != property) {
          (void)SetImageProperty(jpeg_image, property,
                                 GetImageProperty(image, property, exception),
                                 exception);
          property = GetNextImageProperty(image);
        }
        AppendImageToList(&images, jpeg_image);
      }
      (void)RelinquishUniqueFileResource(filename);
    }
    read_info = DestroyImageInfo(read_info);
    image = DestroyImage(image);
    return (GetFirstImageInList(images));
  }
  if ((1UL * MAGICKCORE_QUANTUM_DEPTH) != depth) {
    QuantumAny range;
    size_t length; /*
Compute pixel scaling table.
*/
    length = (size_t)(GetQuantumRange(depth) + 1);
    scale = (Quantum *)AcquireQuantumMemory(length, sizeof(*scale));
    if ((Quantum *)NULL == scale)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    range = GetQuantumRange(depth);
    for (i = 0; (ssize_t)GetQuantumRange(depth) >= i; i++)
      scale[i] = ScaleAnyToQuantum((size_t)i, range);
  }
  if (RLECompression == image->compression) {
    size_t length;
    unsigned int tag; /*
Read RLE offset table.
*/
    for (i = 0; (ssize_t)stream_info->remaining > i; i++)
      (void)ReadBlobByte(image);
    tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
    (void)tag;
    length = (size_t)ReadBlobLSBLong(image);
    stream_info->offset_count = length >> 2;
    if (0 != stream_info->offset_count) {
      MagickOffsetType offset;
      stream_info->offsets = (ssize_t *)AcquireQuantumMemory(
          stream_info->offset_count, sizeof(*stream_info->offsets));
      if ((ssize_t *)NULL == stream_info->offsets)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; (ssize_t)stream_info->offset_count > i; i++)
        stream_info->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(image);
      offset = TellBlob(image);
      for (i = 0; (ssize_t)stream_info->offset_count > i; i++)
        stream_info->offsets[i] += offset;
    }
  }
  for (scene = 0; (ssize_t)number_scenes > scene; scene++) {
    if (MagickFalse != image_info->ping)
      break;
    image->columns = (size_t)width;
    image->rows = (size_t)height;
    image->depth = depth;
    status = SetImageExtent(image, image->columns, image->rows, exception);
    if (MagickFalse == status)
      break;
    image->colorspace = RGBColorspace;
    if (((PixelInfo *)NULL == image->colormap) && (1 == samples_per_pixel)) {
      size_t one;
      one = 1;
      if (0 == colors)
        colors = one << depth;
      if (MagickFalse == AcquireImageColormap(image, one << depth, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if ((int *)NULL != redmap)
        for (i = 0; (ssize_t)colors > i; i++) {
          index = redmap[i];
          if (((Quantum *)NULL != scale) && ((int)max_value >= index))
            index = (int)scale[index];
          image->colormap[i].red = (MagickRealType)index;
        }
      if ((int *)NULL != greenmap)
        for (i = 0; (ssize_t)colors > i; i++) {
          index = greenmap[i];
          if (((Quantum *)NULL != scale) && ((int)max_value >= index))
            index = (int)scale[index];
          image->colormap[i].green = (MagickRealType)index;
        }
      if ((int *)NULL != bluemap)
        for (i = 0; (ssize_t)colors > i; i++) {
          index = bluemap[i];
          if (((Quantum *)NULL != scale) && ((int)max_value >= index))
            index = (int)scale[index];
          image->colormap[i].blue = (MagickRealType)index;
        }
      if ((int *)NULL != graymap)
        for (i = 0; (ssize_t)colors > i; i++) {
          index = graymap[i];
          if (((Quantum *)NULL != scale) && ((int)max_value >= index))
            index = (int)scale[index];
          image->colormap[i].red = (MagickRealType)index;
          image->colormap[i].green = (MagickRealType)index;
          image->colormap[i].blue = (MagickRealType)index;
        }
    }
    if (RLECompression == image->compression) {
      unsigned int tag; /*
Read RLE segment table.
*/
      for (i = 0; (ssize_t)stream_info->remaining > i; i++)
        (void)ReadBlobByte(image);
      tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
      stream_info->remaining = (size_t)ReadBlobLSBLong(image);
      if ((0xFFFEE000 != tag) || (64 >= stream_info->remaining) ||
          (MagickFalse != EOFBlob(image)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      stream_info->count = 0;
      stream_info->segment_count = ReadBlobLSBLong(image);
      if (1 < stream_info->segment_count) {
        bytes_per_pixel = 1;
        depth = 8;
      }
      for (i = 0; 15 > i; i++)
        stream_info->segments[i] = (ssize_t)ReadBlobLSBSignedLong(image);
      stream_info->remaining -= 64;
    }
    if ((1 < samples_per_pixel) && (PlaneInterlace == image->interlace)) { /*
Convert Planar RGB DCM Medical image to pixel packets.
*/
      for (i = 0; (ssize_t)samples_per_pixel > i; i++) {
        for (y = 0; (ssize_t)image->rows > y; y++) {
          q = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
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
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
      }
    } else {
      const char *option;
      int byte;
      PixelPacket pixel; /*
Convert DCM Medical image to pixel packets.
*/
      byte = 0;
      i = 0;
      if ((0 != window_center) && (0 == window_width))
        window_width = (size_t)window_center;
      option = GetImageOption(image_info, "dcm:display-range");
      if ((const char *)NULL != option) {
        if (0 == LocaleCompare(option, "reset"))
          window_width = 0;
      }
      (void)ResetMagickMemory(&pixel, 0, sizeof(pixel));
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          if (1 == samples_per_pixel) {
            int pixel_value;
            if (1 == bytes_per_pixel)
              pixel_value =
                  MagickFalse != polarity
                      ? ((int)max_value - ReadDCMByte(stream_info, image))
                      : ReadDCMByte(stream_info, image);
            else if ((12 != bits_allocated) || (12 != significant_bits)) {
              if (signed_data)
                pixel_value = ReadDCMSignedShort(stream_info, image);
              else
                pixel_value = ReadDCMShort(stream_info, image);
              if (MagickFalse != polarity)
                pixel_value = (int)max_value - pixel_value;
            } else {
              if (0 != (i & 0x01))
                pixel_value = (ReadDCMByte(stream_info, image) << 8) | byte;
              else {
                pixel_value = ReadDCMSignedShort(stream_info, image);
                byte = (int)(pixel_value & 0x0f);
                pixel_value >>= 4;
              }
              i++;
            }
            index = (pixel_value * rescale_slope) + rescale_intercept;
            if (0 == window_width) {
              if (1 == signed_data)
                index -= 32767;
            } else {
              ssize_t window_max, window_min;
              window_min = (ssize_t)ceil((double)window_center -
                                         (window_width - 1.0) / 2.0 - 0.5);
              window_max = (ssize_t)floor((double)window_center +
                                          (window_width - 1.0) / 2.0 + 0.5);
              if (window_min >= (ssize_t)index)
                index = 0;
              else if (window_max < (ssize_t)index)
                index = (int)max_value;
              else
                index = (int)(max_value * (((index - window_center - 0.5) /
                                            (window_width - 1)) +
                                           0.5));
            }
            index &= mask;
            index =
                (int)ConstrainColormapIndex(image, (size_t)index, exception);
            SetPixelIndex(image, (Quantum)index, q);
            pixel.red = (unsigned int)image->colormap[index].red;
            pixel.green = (unsigned int)image->colormap[index].green;
            pixel.blue = (unsigned int)image->colormap[index].blue;
          } else {
            if (1 == bytes_per_pixel) {
              pixel.red = (unsigned int)ReadDCMByte(stream_info, image);
              pixel.green = (unsigned int)ReadDCMByte(stream_info, image);
              pixel.blue = (unsigned int)ReadDCMByte(stream_info, image);
            } else {
              pixel.red = ReadDCMShort(stream_info, image);
              pixel.green = ReadDCMShort(stream_info, image);
              pixel.blue = ReadDCMShort(stream_info, image);
            }
            pixel.red &= mask;
            pixel.green &= mask;
            pixel.blue &= mask;
            if ((Quantum *)NULL != scale) {
              if (GetQuantumRange(depth) >= pixel.red)
                pixel.red = scale[pixel.red];
              if (GetQuantumRange(depth) >= pixel.green)
                pixel.green = scale[pixel.green];
              if (GetQuantumRange(depth) >= pixel.blue)
                pixel.blue = scale[pixel.blue];
            }
          }
          SetPixelRed(image, (Quantum)pixel.red, q);
          SetPixelGreen(image, (Quantum)pixel.green, q);
          SetPixelBlue(image, (Quantum)pixel.blue, q);
          q += GetPixelChannels(image);
        }
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (MagickFalse == status)
            break;
        }
      }
      if (1 < stream_info->segment_count)
        for (y = 0; (ssize_t)image->rows > y; y++) {
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
            if (1 == samples_per_pixel) {
              int pixel_value;
              if (1 == bytes_per_pixel)
                pixel_value =
                    MagickFalse != polarity
                        ? ((int)max_value - ReadDCMByte(stream_info, image))
                        : ReadDCMByte(stream_info, image);
              else if ((12 != bits_allocated) || (12 != significant_bits)) {
                pixel_value =
                    (int)(MagickFalse != polarity
                              ? (max_value - ReadDCMShort(stream_info, image))
                              : ReadDCMShort(stream_info, image));
                if (1 == signed_data)
                  pixel_value = ((signed short)pixel_value);
              } else {
                if (0 != (i & 0x01))
                  pixel_value = (ReadDCMByte(stream_info, image) << 8) | byte;
                else {
                  pixel_value = ReadDCMShort(stream_info, image);
                  byte = (int)(pixel_value & 0x0f);
                  pixel_value >>= 4;
                }
                i++;
              }
              index = (pixel_value * rescale_slope) + rescale_intercept;
              if (0 == window_width) {
                if (1 == signed_data)
                  index -= 32767;
              } else {
                ssize_t window_max, window_min;
                window_min = (ssize_t)ceil((double)window_center -
                                           (window_width - 1.0) / 2.0 - 0.5);
                window_max = (ssize_t)floor((double)window_center +
                                            (window_width - 1.0) / 2.0 + 0.5);
                if (window_min >= (ssize_t)index)
                  index = 0;
                else if (window_max < (ssize_t)index)
                  index = (int)max_value;
                else
                  index = (int)(max_value * (((index - window_center - 0.5) /
                                              (window_width - 1)) +
                                             0.5));
              }
              index &= mask;
              index =
                  (int)ConstrainColormapIndex(image, (size_t)index, exception);
              SetPixelIndex(image,
                            (Quantum)(((size_t)GetPixelIndex(image, q)) |
                                      (((size_t)index) << 8)),
                            q);
              pixel.red = (unsigned int)image->colormap[index].red;
              pixel.green = (unsigned int)image->colormap[index].green;
              pixel.blue = (unsigned int)image->colormap[index].blue;
            } else {
              if (1 == bytes_per_pixel) {
                pixel.red = (unsigned int)ReadDCMByte(stream_info, image);
                pixel.green = (unsigned int)ReadDCMByte(stream_info, image);
                pixel.blue = (unsigned int)ReadDCMByte(stream_info, image);
              } else {
                pixel.red = ReadDCMShort(stream_info, image);
                pixel.green = ReadDCMShort(stream_info, image);
                pixel.blue = ReadDCMShort(stream_info, image);
              }
              pixel.red &= mask;
              pixel.green &= mask;
              pixel.blue &= mask;
              if ((Quantum *)NULL != scale) {
                pixel.red = scale[pixel.red];
                pixel.green = scale[pixel.green];
                pixel.blue = scale[pixel.blue];
              }
            }
            SetPixelRed(image,
                        (Quantum)(((size_t)GetPixelRed(image, q)) |
                                  (((size_t)pixel.red) << 8)),
                        q);
            SetPixelGreen(image,
                          (Quantum)(((size_t)GetPixelGreen(image, q)) |
                                    (((size_t)pixel.green) << 8)),
                          q);
            SetPixelBlue(image,
                         (Quantum)(((size_t)GetPixelBlue(image, q)) |
                                   (((size_t)pixel.blue) << 8)),
                         q);
            q += GetPixelChannels(image);
          }
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
    }
    if (MagickFalse != SetImageGray(image, exception))
      (void)SetImageColorspace(image, GRAYColorspace, exception);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    } /*
Proceed to next image.
*/
    if (0 != image_info->number_scenes)
      if ((image_info->scene + image_info->number_scenes - 1) <= image->scene)
        break;
    if ((ssize_t)(number_scenes - 1) > scene) { /*
Allocate next image structure.
*/
      AcquireNextImage(image_info, image, exception);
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
  } /*
Free resources.
*/
  if ((ssize_t *)NULL != stream_info->offsets)
    stream_info->offsets =
        (ssize_t *)RelinquishMagickMemory(stream_info->offsets);
  stream_info = (DCMStreamInfo *)RelinquishMagickMemory(stream_info);
  if ((Quantum *)NULL != scale)
    scale = (Quantum *)RelinquishMagickMemory(scale);
  if ((int *)NULL != graymap)
    graymap = (int *)RelinquishMagickMemory(graymap);
  if ((int *)NULL != bluemap)
    bluemap = (int *)RelinquishMagickMemory(bluemap);
  if ((int *)NULL != greenmap)
    greenmap = (int *)RelinquishMagickMemory(greenmap);
  if ((int *)NULL != redmap)
    redmap = (int *)RelinquishMagickMemory(redmap);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}