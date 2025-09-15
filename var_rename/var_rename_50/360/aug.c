static Image *ReadDCMImage(const ImageInfo *parameters, ExceptionInfo *list) {
  char seg[MagickPathExtent], magic[MagickPathExtent], magick[MagickPathExtent],
      top[MagickPathExtent];
  DCMStreamInfo *verdef;
  Image *image;
  int *ms, datum, *user_data, *samples_per_pixel, index, *redmap;
  MagickBooleanType types_size, bits, vector, sequence, prog;
  MagickOffsetType offset;
  Quantum *scale;
  register ssize_t i, x;
  register Quantum *depth;
  register unsigned char *line;
  size_t offs, bytes_per_pixel, avail_in, depth, delta, sk, output_len,
      max_value, number_scenes, quantum, samples_per_pixel, pixel,
      significant_bits, opcode, width, opacity;
  ssize_t count, rescale_intercept, tile_width, scene, s, rec;
  unsigned char *x0;
  unsigned short group, element; /*
Open image file.
*/
  assert(parameters != (const ImageInfo *)NULL);
  assert(parameters->signature == MagickCoreSignature);
  if (parameters->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         parameters->alpha);
  assert(list != (ExceptionInfo *)NULL);
  assert(list->signature == MagickCoreSignature);
  image = AcquireImage(parameters, list);
  opcode = OpenBlob(parameters, image, ReadBinaryBlobMode, list);
  if (opcode == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  image->depth = 8UL;
  image->endian = LSBEndian; /*
Read DCM preamble.
*/
  verdef = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*verdef));
  if (verdef == (DCMStreamInfo *)NULL)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(verdef, 0, sizeof(*verdef));
  count = ReadBlob(image, 128, (unsigned char *)magick);
  if (count != 128)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  count = ReadBlob(image, 4, (unsigned char *)magick);
  if ((count != 4) || (LocaleNCompare(magick, "DICM", 4) != 0)) {
    offset = SeekBlob(image, 0L, SEEK_SET);
    if (offset < 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  } /*
Read DCM Medical image.
*/
  (void)CopyMagickString(top, "MONOCHROME1 ", MagickPathExtent);
  offs = 8;
  bytes_per_pixel = 1;
  vector = MagickFalse;
  x0 = (unsigned char *)NULL;
  depth = 8;
  element = 0;
  seg[2] = '\0';
  types_size = MagickFalse;
  avail_in = 0;
  redmap = (int *)NULL;
  user_data = (int *)NULL;
  ms = (int *)NULL;
  samples_per_pixel = (int *)NULL;
  delta = 0;
  max_value = 255UL;
  output_len = 0xffff;
  number_scenes = 1;
  rescale_intercept = 0;
  tile_width = 1;
  samples_per_pixel = 1;
  scale = (Quantum *)NULL;
  sequence = MagickFalse;
  pixel = (~0UL);
  significant_bits = 0;
  prog = MagickFalse;
  bits = MagickFalse;
  width = 0;
  s = 0;
  opacity = 0;
  for (group = 0; (group != 0x7FE0) || (element != 0x0010) ||
                  (sequence != MagickFalse);) { /*
Read a group.
*/
    image->offset = (ssize_t)TellBlob(image);
    group = ReadBlobLSBShort(image);
    element = ReadBlobLSBShort(image);
    if ((group != 0x0002) && (image->endian == MSBEndian)) {
      group = (unsigned short)((group << 8) | ((group >> 8) & 0xFF));
      element = (unsigned short)((element << 8) | ((element >> 8) & 0xFF));
    }
    quantum = 0; /*
Find corresponding VR for this group and element.
*/
    for (i = 0; dicom_info[i].group < 0xffff; i++)
      if ((group == dicom_info[i].group) && (element == dicom_info[i].element))
        break;
    (void)CopyMagickString(magic, dicom_info[i].vr, MagickPathExtent);
    count = ReadBlob(image, 2, (unsigned char *)seg);
    if (count != 2)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader"); /*
Check for "explicitness", but meta-file headers always explicit.
*/
    if ((types_size == MagickFalse) && (group != 0x0002))
      types_size = (isupper((unsigned char)*seg) != MagickFalse) &&
                           (isupper((unsigned char)*(seg + 1)) != MagickFalse)
                       ? MagickTrue
                       : MagickFalse;
    prog = ((group == 0x0002) && (bits == MagickFalse)) ||
                   (types_size != MagickFalse)
               ? MagickTrue
               : MagickFalse;
    if ((prog != MagickFalse) && (strncmp(magic, "xs", 2) == 0))
      (void)CopyMagickString(magic, seg, MagickPathExtent);
    if ((prog == MagickFalse) || (strncmp(magic, "!!", 2) == 0)) {
      offset = SeekBlob(image, (MagickOffsetType)-2, SEEK_CUR);
      if (offset < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      quantum = 4;
    } else { /*
Assume explicit type.
*/
      quantum = 2;
      if ((strncmp(seg, "OB", 2) == 0) || (strncmp(seg, "UN", 2) == 0) ||
          (strncmp(seg, "OW", 2) == 0) || (strncmp(seg, "SQ", 2) == 0)) {
        (void)ReadBlobLSBShort(image);
        quantum = 4;
      }
    }
    datum = 0;
    if (quantum == 4) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedLong(image);
      else
        datum = ReadBlobSignedLong(image);
    } else if (quantum == 2) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedShort(image);
      else
        datum = ReadBlobSignedShort(image);
    }
    quantum = 0;
    sk = 1;
    if (datum != 0) {
      if ((strncmp(magic, "SS", 2) == 0) || (strncmp(magic, "US", 2) == 0))
        quantum = 2;
      else if ((strncmp(magic, "UL", 2) == 0) ||
               (strncmp(magic, "SL", 2) == 0) || (strncmp(magic, "FL", 2) == 0))
        quantum = 4;
      else if (strncmp(magic, "FD", 2) != 0)
        quantum = 1;
      else
        quantum = 8;
      if (datum != ~0)
        sk = (size_t)datum / quantum;
      else { /*
Sequence and item of undefined length.
*/
        quantum = 0;
        sk = 0;
      }
    }
    if (parameters->verbose != MagickFalse) { /*
Display Dicom info.
*/
      if (prog == MagickFalse)
        seg[0] = '\0';
      for (i = 0; dicom_info[i].scan != (char *)NULL; i++)
        if ((group == dicom_info[i].group) &&
            (element == dicom_info[i].element))
          break;
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)image->offset, (long)sk, magic, seg,
                             (unsigned long)group, (unsigned long)element);
      if (dicom_info[i].scan != (char *)NULL)
        (void)FormatLocaleFile(stdout, " %s", dicom_info[i].scan);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((sequence == MagickFalse) && (group == 0x7FE0) && (element == 0x0010)) {
      if (parameters->verbose != MagickFalse)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    } /*
Allocate space and read an array.
*/
    x0 = (unsigned char *)NULL;
    if ((sk == 1) && (quantum == 1))
      datum = ReadBlobByte(image);
    else if ((sk == 1) && (quantum == 2)) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedShort(image);
      else
        datum = ReadBlobSignedShort(image);
    } else if ((sk == 1) && (quantum == 4)) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedLong(image);
      else
        datum = ReadBlobSignedLong(image);
    } else if ((quantum != 0) && (sk != 0)) {
      if (~sk >= 1)
        x0 = (unsigned char *)AcquireQuantumMemory(sk + 1,
                                                   quantum * sizeof(*x0));
      if (x0 == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      count = ReadBlob(image, (size_t)quantum * sk, x0);
      if (count != (ssize_t)(quantum * sk)) {
        if (parameters->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)count, (int)quantum, (int)sk, (int)group);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      x0[sk * quantum] = '\0';
    } else if ((unsigned int)datum == 0xFFFFFFFFU) {
      sequence = MagickTrue;
      continue;
    }
    if ((unsigned int)((group << 16) | element) == 0xFFFEE0DD) {
      if (x0 != (unsigned char *)NULL)
        x0 = (unsigned char *)RelinquishMagickMemory(x0);
      sequence = MagickFalse;
      continue;
    }
    if (sequence != MagickFalse) {
      if (x0 != (unsigned char *)NULL)
        x0 = (unsigned char *)RelinquishMagickMemory(x0);
      continue;
    }
    switch (group) {
    case 0x0002: {
      switch (element) {
      case 0x0010: {
        char transfer_syntax[MagickPathExtent]; /*
Transfer Syntax.
*/
        if ((datum == 0) && (bits == MagickFalse)) {
          bits = MagickTrue;
          (void)SeekBlob(image, (MagickOffsetType)0, SEEK_SET);
          group = 0;
          element = 0;
          if (parameters->verbose != MagickFalse)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *transfer_syntax = '\0';
        if (x0 != (unsigned char *)NULL)
          (void)CopyMagickString(transfer_syntax, (char *)x0, MagickPathExtent);
        if (parameters->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)transfer_syntax);
        if (strncmp(transfer_syntax, "1.2.840.10008.1.2", 17) == 0) {
          int count, repeat, number_colors;
          number_colors = 1;
          repeat = 0;
          if (strlen(transfer_syntax) > 17) {
            count =
                sscanf(transfer_syntax + 17, ".%d.%d", &number_colors, &repeat);
            if (count < 1)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (number_colors) {
          case 1: {
            image->endian = LSBEndian;
            break;
          }
          case 2: {
            image->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((repeat >= 80) && (repeat <= 81))
              image->compression = JPEGCompression;
            else if ((repeat >= 90) && (repeat <= 93))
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
        for (i = 0; i < (ssize_t)MagickMin(sk, MagickPathExtent - 1); i++)
          top[i] = (char)x0[i];
        top[i] = '\0';
        vector =
            LocaleCompare(top, "MONOCHROME1 ") == 0 ? MagickTrue : MagickFalse;
        break;
      }
      case 0x0006: { /*
Planar configuration.
*/
        if (datum == 1)
          image->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: { /*
Number of frames.
*/
        number_scenes = StringToUnsignedLong((char *)x0);
        break;
      }
      case 0x0010: { /*
Image rows.
*/
        delta = (size_t)datum;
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
        offs = (size_t)datum;
        bytes_per_pixel = 1;
        if (datum > 8)
          bytes_per_pixel = 2;
        depth = offs;
        if (depth > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        max_value = (1UL << offs) - 1;
        break;
      }
      case 0x0101: { /*
Bits stored.
*/
        significant_bits = (size_t)datum;
        bytes_per_pixel = 1;
        if (significant_bits > 8)
          bytes_per_pixel = 2;
        depth = significant_bits;
        if (depth > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        max_value = (1UL << significant_bits) - 1;
        output_len = (size_t)GetQuantumRange(significant_bits);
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
        pixel = (size_t)datum;
        break;
      }
      case 0x1050: { /*
Visible pixel range: center.
*/
        if (x0 != (unsigned char *)NULL)
          s = (ssize_t)StringToLong((char *)x0);
        break;
      }
      case 0x1051: { /*
Visible pixel range: width.
*/
        if (x0 != (unsigned char *)NULL)
          opacity = StringToUnsignedLong((char *)x0);
        break;
      }
      case 0x1052: { /*
Rescale intercept
*/
        if (x0 != (unsigned char *)NULL)
          rescale_intercept = (ssize_t)StringToLong((char *)x0);
        break;
      }
      case 0x1053: { /*
Rescale slope
*/
        if (x0 != (unsigned char *)NULL)
          tile_width = (ssize_t)StringToLong((char *)x0);
        break;
      }
      case 0x1200:
      case 0x3006: { /*
Populate graymap.
*/
        if (x0 == (unsigned char *)NULL)
          break;
        avail_in = (size_t)(sk / bytes_per_pixel);
        datum = (int)avail_in;
        samples_per_pixel = (int *)AcquireQuantumMemory(
            (size_t)avail_in, sizeof(*samples_per_pixel));
        if (samples_per_pixel == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = 0; i < (ssize_t)avail_in; i++)
          if (bytes_per_pixel == 1)
            samples_per_pixel[i] = (int)x0[i];
          else
            samples_per_pixel[i] = (int)((short *)x0)[i];
        break;
      }
      case 0x1201: {
        unsigned short index; /*
Populate redmap.
*/
        if (x0 == (unsigned char *)NULL)
          break;
        avail_in = (size_t)(sk / 2);
        datum = (int)avail_in;
        redmap = (int *)AcquireQuantumMemory((size_t)avail_in, sizeof(*redmap));
        if (redmap == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        line = x0;
        for (i = 0; i < (ssize_t)avail_in; i++) {
          if (image->endian == MSBEndian)
            index = (unsigned short)((*line << 8) | *(line + 1));
          else
            index = (unsigned short)(*line | (*(line + 1) << 8));
          redmap[i] = (int)index;
          line += 2;
        }
        break;
      }
      case 0x1202: {
        unsigned short index; /*
Populate greenmap.
*/
        if (x0 == (unsigned char *)NULL)
          break;
        avail_in = (size_t)(sk / 2);
        datum = (int)avail_in;
        user_data =
            (int *)AcquireQuantumMemory((size_t)avail_in, sizeof(*user_data));
        if (user_data == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        line = x0;
        for (i = 0; i < (ssize_t)avail_in; i++) {
          if (image->endian == MSBEndian)
            index = (unsigned short)((*line << 8) | *(line + 1));
          else
            index = (unsigned short)(*line | (*(line + 1) << 8));
          user_data[i] = (int)index;
          line += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short index; /*
Populate bluemap.
*/
        if (x0 == (unsigned char *)NULL)
          break;
        avail_in = (size_t)(sk / 2);
        datum = (int)avail_in;
        ms = (int *)AcquireQuantumMemory((size_t)avail_in, sizeof(*ms));
        if (ms == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        line = x0;
        for (i = 0; i < (ssize_t)avail_in; i++) {
          if (image->endian == MSBEndian)
            index = (unsigned short)((*line << 8) | *(line + 1));
          else
            index = (unsigned short)(*line | (*(line + 1) << 8));
          ms[i] = (int)index;
          line += 2;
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
        if ((x0 != (unsigned char *)NULL) &&
            (strncmp((char *)x0, "INVERSE", 7) == 0))
          vector = MagickTrue;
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
    if (x0 != (unsigned char *)NULL) {
      char *net;
      for (i = 0; dicom_info[i].scan != (char *)NULL; i++)
        if ((group == dicom_info[i].group) &&
            (element == dicom_info[i].element))
          break;
      if (dicom_info[i].scan != (char *)NULL) {
        net = AcquireString("dcm:");
        (void)ConcatenateString(&net, dicom_info[i].scan);
        for (i = 0; i < (ssize_t)MagickMax(sk, 4); i++)
          if (isprint((int)x0[i]) == MagickFalse)
            break;
        if ((i == (ssize_t)sk) || (sk > 4)) {
          (void)SubstituteString(&net, " ", "");
          (void)SetImageProperty(image, net, (char *)x0, list);
        }
        net = DestroyString(net);
      }
    }
    if (parameters->verbose != MagickFalse) {
      if (x0 == (unsigned char *)NULL)
        (void)FormatLocaleFile(stdout, "%d\n", datum);
      else { /*
Display group data.
*/
        for (i = 0; i < (ssize_t)MagickMax(sk, 4); i++)
          if (isprint((int)x0[i]) == MagickFalse)
            break;
        if ((i != (ssize_t)sk) && (sk <= 4)) {
          ssize_t j;
          datum = 0;
          for (j = (ssize_t)sk - 1; j >= 0; j--)
            datum = (256 * datum + x0[j]);
          (void)FormatLocaleFile(stdout, "%d", datum);
        } else
          for (i = 0; i < (ssize_t)sk; i++)
            if (isprint((int)x0[i]) != MagickFalse)
              (void)FormatLocaleFile(stdout, "%c", x0[i]);
            else
              (void)FormatLocaleFile(stdout, "%c", '.');
        (void)FormatLocaleFile(stdout, "\n");
      }
    }
    if (x0 != (unsigned char *)NULL)
      x0 = (unsigned char *)RelinquishMagickMemory(x0);
    if (EOFBlob(image) != MagickFalse) {
      ThrowFileException(list, CorruptImageError, "UnexpectedEndOfFile",
                         image->alpha);
      break;
    }
  }
  if ((width == 0) || (delta == 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  image->columns = (size_t)width;
  image->rows = (size_t)delta;
  if (pixel == 0xffff)
    pixel = (size_t)(significant_bits == 16 ? 1 : 0);
  if ((image->compression == JPEGCompression) ||
      (image->compression == JPEG2000Compression)) {
    Image *images;
    ImageInfo *retval;
    int c;
    size_t sk;
    unsigned int tag; /*
Read offset table.
*/
    for (i = 0; i < (ssize_t)verdef->remaining; i++)
      (void)ReadBlobByte(image);
    tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
    (void)tag;
    sk = (size_t)ReadBlobLSBLong(image);
    verdef->offset_count = sk >> 2;
    if (verdef->offset_count != 0) {
      MagickOffsetType offset;
      verdef->offsets = (ssize_t *)AcquireQuantumMemory(
          verdef->offset_count, sizeof(*verdef->offsets));
      if (verdef->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; i < (ssize_t)verdef->offset_count; i++)
        verdef->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(image);
      offset = TellBlob(image);
      for (i = 0; i < (ssize_t)verdef->offset_count; i++)
        verdef->offsets[i] += offset;
    } /*
Handle non-native image formats.
*/
    retval = CloneImageInfo(parameters);
    SetImageInfoBlob(retval, (void *)NULL, 0);
    images = NewImageList();
    for (scene = 0; scene < (ssize_t)number_scenes; scene++) {
      char alpha[MagickPathExtent];
      const char *property;
      FILE *file;
      Image *jpeg_image;
      int unique_file;
      unsigned int tag;
      tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
      sk = (size_t)ReadBlobLSBLong(image);
      if (tag == 0xFFFEE0DD)
        break; /* sequence delimiter tag */
      if (tag != 0xFFFEE000)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      file = (FILE *)NULL;
      unique_file = AcquireUniqueFileResource(alpha);
      if (unique_file != -1)
        file = fdopen(unique_file, "wb");
      if (file == (FILE *)NULL) {
        (void)RelinquishUniqueFileResource(alpha);
        ThrowFileException(list, FileOpenError, "UnableToCreateTemporaryFile",
                           alpha);
        break;
      }
      for (; sk != 0; sk--) {
        c = ReadBlobByte(image);
        if (c == EOF) {
          ThrowFileException(list, CorruptImageError, "UnexpectedEndOfFile",
                             image->alpha);
          break;
        }
        (void)fputc(c, file);
      }
      (void)fclose(file);
      (void)FormatLocaleString(retval->alpha, MagickPathExtent, "jpeg:%s",
                               alpha);
      if (image->compression == JPEG2000Compression)
        (void)FormatLocaleString(retval->alpha, MagickPathExtent, "j2k:%s",
                                 alpha);
      jpeg_image = ReadImage(retval, list);
      if (jpeg_image != (Image *)NULL) {
        ResetImagePropertyIterator(image);
        property = GetNextImageProperty(image);
        while (property != (const char *)NULL) {
          (void)SetImageProperty(jpeg_image, property,
                                 GetImageProperty(image, property, list), list);
          property = GetNextImageProperty(image);
        }
        AppendImageToList(&images, jpeg_image);
      }
      (void)RelinquishUniqueFileResource(alpha);
    }
    retval = DestroyImageInfo(retval);
    image = DestroyImage(image);
    return (GetFirstImageInList(images));
  }
  if (depth != (1UL * MAGICKCORE_QUANTUM_DEPTH)) {
    QuantumAny rbin;
    size_t sk; /*
Compute pixel scaling table.
*/
    sk = (size_t)(GetQuantumRange(depth) + 1);
    scale = (Quantum *)AcquireQuantumMemory(sk, sizeof(*scale));
    if (scale == (Quantum *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    rbin = GetQuantumRange(depth);
    for (i = 0; i < (ssize_t)(GetQuantumRange(depth) + 1); i++)
      scale[i] = ScaleAnyToQuantum((size_t)i, rbin);
  }
  if (image->compression == RLECompression) {
    size_t sk;
    unsigned int tag; /*
Read RLE offset table.
*/
    for (i = 0; i < (ssize_t)verdef->remaining; i++)
      (void)ReadBlobByte(image);
    tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
    (void)tag;
    sk = (size_t)ReadBlobLSBLong(image);
    verdef->offset_count = sk >> 2;
    if (verdef->offset_count != 0) {
      MagickOffsetType offset;
      verdef->offsets = (ssize_t *)AcquireQuantumMemory(
          verdef->offset_count, sizeof(*verdef->offsets));
      if (verdef->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; i < (ssize_t)verdef->offset_count; i++)
        verdef->offsets[i] = (ssize_t)ReadBlobLSBSignedLong(image);
      offset = TellBlob(image);
      for (i = 0; i < (ssize_t)verdef->offset_count; i++)
        verdef->offsets[i] += offset;
    }
  }
  for (scene = 0; scene < (ssize_t)number_scenes; scene++) {
    if (parameters->ping != MagickFalse)
      break;
    image->columns = (size_t)width;
    image->rows = (size_t)delta;
    image->depth = depth;
    opcode = SetImageExtent(image, image->columns, image->rows, list);
    if (opcode == MagickFalse)
      break;
    image->colorspace = RGBColorspace;
    if ((image->colormap == (PixelInfo *)NULL) && (samples_per_pixel == 1)) {
      size_t aux;
      aux = 1;
      if (avail_in == 0)
        avail_in = aux << depth;
      if (AcquireImageColormap(image, aux << depth, list) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (redmap != (int *)NULL)
        for (i = 0; i < (ssize_t)avail_in; i++) {
          index = redmap[i];
          if ((scale != (Quantum *)NULL) && (index <= (int)max_value))
            index = (int)scale[index];
          image->colormap[i].scene = (MagickRealType)index;
        }
      if (user_data != (int *)NULL)
        for (i = 0; i < (ssize_t)avail_in; i++) {
          index = user_data[i];
          if ((scale != (Quantum *)NULL) && (index <= (int)max_value))
            index = (int)scale[index];
          image->colormap[i].xid = (MagickRealType)index;
        }
      if (ms != (int *)NULL)
        for (i = 0; i < (ssize_t)avail_in; i++) {
          index = ms[i];
          if ((scale != (Quantum *)NULL) && (index <= (int)max_value))
            index = (int)scale[index];
          image->colormap[i].blue = (MagickRealType)index;
        }
      if (samples_per_pixel != (int *)NULL)
        for (i = 0; i < (ssize_t)avail_in; i++) {
          index = samples_per_pixel[i];
          if ((scale != (Quantum *)NULL) && (index <= (int)max_value))
            index = (int)scale[index];
          image->colormap[i].scene = (MagickRealType)index;
          image->colormap[i].xid = (MagickRealType)index;
          image->colormap[i].blue = (MagickRealType)index;
        }
    }
    if (image->compression == RLECompression) {
      unsigned int tag; /*
Read RLE segment table.
*/
      for (i = 0; i < (ssize_t)verdef->remaining; i++)
        (void)ReadBlobByte(image);
      tag = (ReadBlobLSBShort(image) << 16) | ReadBlobLSBShort(image);
      verdef->remaining = (size_t)ReadBlobLSBLong(image);
      if ((tag != 0xFFFEE000) || (verdef->remaining <= 64) ||
          (EOFBlob(image) != MagickFalse))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      verdef->count = 0;
      verdef->segment_count = ReadBlobLSBLong(image);
      if (verdef->segment_count > 1) {
        bytes_per_pixel = 1;
        depth = 8;
      }
      for (i = 0; i < 15; i++)
        verdef->segments[i] = (ssize_t)ReadBlobLSBSignedLong(image);
      verdef->remaining -= 64;
    }
    if ((samples_per_pixel > 1) && (image->interlace == PlaneInterlace)) { /*
Convert Planar RGB DCM Medical image to pixel packets.
*/
      for (i = 0; i < (ssize_t)samples_per_pixel; i++) {
        for (rec = 0; rec < (ssize_t)image->rows; rec++) {
          depth = GetAuthenticPixels(image, 0, rec, image->columns, 1, list);
          if (depth == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)image->columns; x++) {
            switch ((int)i) {
            case 0: {
              SetPixelRed(
                  image,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(verdef, image)),
                  depth);
              break;
            }
            case 1: {
              SetPixelGreen(
                  image,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(verdef, image)),
                  depth);
              break;
            }
            case 2: {
              SetPixelBlue(
                  image,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(verdef, image)),
                  depth);
              break;
            }
            case 3: {
              SetPixelAlpha(
                  image,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(verdef, image)),
                  depth);
              break;
            }
            default:
              break;
            }
            depth += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, list) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            opcode = SetImageProgress(image, LoadImageTag,
                                      (MagickOffsetType)rec, image->rows);
            if (opcode == MagickFalse)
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
      if ((s != 0) && (opacity == 0))
        opacity = (size_t)s;
      option = GetImageOption(parameters, "dcm:display-range");
      if (option != (const char *)NULL) {
        if (LocaleCompare(option, "reset") == 0)
          opacity = 0;
      }
      (void)ResetMagickMemory(&pixel, 0, sizeof(pixel));
      for (rec = 0; rec < (ssize_t)image->rows; rec++) {
        depth = QueueAuthenticPixels(image, 0, rec, image->columns, 1, list);
        if (depth == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          if (samples_per_pixel == 1) {
            int out;
            if (bytes_per_pixel == 1)
              out = vector != MagickFalse
                        ? ((int)max_value - ReadDCMByte(verdef, image))
                        : ReadDCMByte(verdef, image);
            else if ((offs != 12) || (significant_bits != 12)) {
              if (pixel)
                out = ReadDCMSignedShort(verdef, image);
              else
                out = ReadDCMShort(verdef, image);
              if (vector != MagickFalse)
                out = (int)max_value - out;
            } else {
              if ((i & 0x01) != 0)
                out = (ReadDCMByte(verdef, image) << 8) | byte;
              else {
                out = ReadDCMSignedShort(verdef, image);
                byte = (int)(out & 0x0f);
                out >>= 4;
              }
              i++;
            }
            index = (out * tile_width) + rescale_intercept;
            if (opacity == 0) {
              if (pixel == 1)
                index -= 32767;
            } else {
              ssize_t window_max, pi;
              pi = (ssize_t)ceil((double)s - (opacity - 1.0) / 2.0 - 0.5);
              window_max =
                  (ssize_t)floor((double)s + (opacity - 1.0) / 2.0 + 0.5);
              if ((ssize_t)index <= pi)
                index = 0;
              else if ((ssize_t)index > window_max)
                index = (int)max_value;
              else
                index = (int)(max_value *
                              (((index - s - 0.5) / (opacity - 1)) + 0.5));
            }
            index &= output_len;
            index = (int)ConstrainColormapIndex(image, (size_t)index, list);
            SetPixelIndex(image, (Quantum)index, depth);
            pixel.scene = (unsigned int)image->colormap[index].scene;
            pixel.xid = (unsigned int)image->colormap[index].xid;
            pixel.blue = (unsigned int)image->colormap[index].blue;
          } else {
            if (bytes_per_pixel == 1) {
              pixel.scene = (unsigned int)ReadDCMByte(verdef, image);
              pixel.xid = (unsigned int)ReadDCMByte(verdef, image);
              pixel.blue = (unsigned int)ReadDCMByte(verdef, image);
            } else {
              pixel.scene = ReadDCMShort(verdef, image);
              pixel.xid = ReadDCMShort(verdef, image);
              pixel.blue = ReadDCMShort(verdef, image);
            }
            pixel.scene &= output_len;
            pixel.xid &= output_len;
            pixel.blue &= output_len;
            if (scale != (Quantum *)NULL) {
              pixel.scene = scale[pixel.scene];
              pixel.xid = scale[pixel.xid];
              pixel.blue = scale[pixel.blue];
            }
          }
          SetPixelRed(image, (Quantum)pixel.scene, depth);
          SetPixelGreen(image, (Quantum)pixel.xid, depth);
          SetPixelBlue(image, (Quantum)pixel.blue, depth);
          depth += GetPixelChannels(image);
        }
        if (SyncAuthenticPixels(image, list) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          opcode = SetImageProgress(image, LoadImageTag, (MagickOffsetType)rec,
                                    image->rows);
          if (opcode == MagickFalse)
            break;
        }
      }
      if (verdef->segment_count > 1)
        for (rec = 0; rec < (ssize_t)image->rows; rec++) {
          depth = QueueAuthenticPixels(image, 0, rec, image->columns, 1, list);
          if (depth == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)image->columns; x++) {
            if (samples_per_pixel == 1) {
              int out;
              if (bytes_per_pixel == 1)
                out = vector != MagickFalse
                          ? ((int)max_value - ReadDCMByte(verdef, image))
                          : ReadDCMByte(verdef, image);
              else if ((offs != 12) || (significant_bits != 12)) {
                out = (int)(vector != MagickFalse
                                ? (max_value - ReadDCMShort(verdef, image))
                                : ReadDCMShort(verdef, image));
                if (pixel == 1)
                  out = ((signed short)out);
              } else {
                if ((i & 0x01) != 0)
                  out = (ReadDCMByte(verdef, image) << 8) | byte;
                else {
                  out = ReadDCMShort(verdef, image);
                  byte = (int)(out & 0x0f);
                  out >>= 4;
                }
                i++;
              }
              index = (out * tile_width) + rescale_intercept;
              if (opacity == 0) {
                if (pixel == 1)
                  index -= 32767;
              } else {
                ssize_t window_max, pi;
                pi = (ssize_t)ceil((double)s - (opacity - 1.0) / 2.0 - 0.5);
                window_max =
                    (ssize_t)floor((double)s + (opacity - 1.0) / 2.0 + 0.5);
                if ((ssize_t)index <= pi)
                  index = 0;
                else if ((ssize_t)index > window_max)
                  index = (int)max_value;
                else
                  index = (int)(max_value *
                                (((index - s - 0.5) / (opacity - 1)) + 0.5));
              }
              index &= output_len;
              index = (int)ConstrainColormapIndex(image, (size_t)index, list);
              SetPixelIndex(image,
                            (Quantum)(((size_t)GetPixelIndex(image, depth)) |
                                      (((size_t)index) << 8)),
                            depth);
              pixel.scene = (unsigned int)image->colormap[index].scene;
              pixel.xid = (unsigned int)image->colormap[index].xid;
              pixel.blue = (unsigned int)image->colormap[index].blue;
            } else {
              if (bytes_per_pixel == 1) {
                pixel.scene = (unsigned int)ReadDCMByte(verdef, image);
                pixel.xid = (unsigned int)ReadDCMByte(verdef, image);
                pixel.blue = (unsigned int)ReadDCMByte(verdef, image);
              } else {
                pixel.scene = ReadDCMShort(verdef, image);
                pixel.xid = ReadDCMShort(verdef, image);
                pixel.blue = ReadDCMShort(verdef, image);
              }
              pixel.scene &= output_len;
              pixel.xid &= output_len;
              pixel.blue &= output_len;
              if (scale != (Quantum *)NULL) {
                pixel.scene = scale[pixel.scene];
                pixel.xid = scale[pixel.xid];
                pixel.blue = scale[pixel.blue];
              }
            }
            SetPixelRed(image,
                        (Quantum)(((size_t)GetPixelRed(image, depth)) |
                                  (((size_t)pixel.scene) << 8)),
                        depth);
            SetPixelGreen(image,
                          (Quantum)(((size_t)GetPixelGreen(image, depth)) |
                                    (((size_t)pixel.xid) << 8)),
                          depth);
            SetPixelBlue(image,
                         (Quantum)(((size_t)GetPixelBlue(image, depth)) |
                                   (((size_t)pixel.blue) << 8)),
                         depth);
            depth += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, list) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            opcode = SetImageProgress(image, LoadImageTag,
                                      (MagickOffsetType)rec, image->rows);
            if (opcode == MagickFalse)
              break;
          }
        }
    }
    if (SetImageGray(image, list) != MagickFalse)
      (void)SetImageColorspace(image, GRAYColorspace, list);
    if (EOFBlob(image) != MagickFalse) {
      ThrowFileException(list, CorruptImageError, "UnexpectedEndOfFile",
                         image->alpha);
      break;
    } /*
Proceed to next image.
*/
    if (parameters->number_scenes != 0)
      if (image->scene >= (parameters->scene + parameters->number_scenes - 1))
        break;
    if (scene < (ssize_t)(number_scenes - 1)) { /*
Allocate next image structure.
*/
      AcquireNextImage(parameters, image, list);
      if (GetNextImageInList(image) == (Image *)NULL) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      opcode = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (opcode == MagickFalse)
        break;
    }
  } /*
Free resources.
*/
  if (verdef->offsets != (ssize_t *)NULL)
    verdef->offsets = (ssize_t *)RelinquishMagickMemory(verdef->offsets);
  verdef = (DCMStreamInfo *)RelinquishMagickMemory(verdef);
  if (scale != (Quantum *)NULL)
    scale = (Quantum *)RelinquishMagickMemory(scale);
  if (samples_per_pixel != (int *)NULL)
    samples_per_pixel = (int *)RelinquishMagickMemory(samples_per_pixel);
  if (ms != (int *)NULL)
    ms = (int *)RelinquishMagickMemory(ms);
  if (user_data != (int *)NULL)
    user_data = (int *)RelinquishMagickMemory(user_data);
  if (redmap != (int *)NULL)
    redmap = (int *)RelinquishMagickMemory(redmap);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}