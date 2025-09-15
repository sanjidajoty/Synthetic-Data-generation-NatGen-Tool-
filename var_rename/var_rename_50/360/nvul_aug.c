static Image *ReadDCMImage(const ImageInfo *y0, ExceptionInfo *exception) {
  char flags[MagickPathExtent], implicit_vr[MagickPathExtent],
      magick[MagickPathExtent], photometric[MagickPathExtent];
  DCMStreamInfo *rq_iov;
  Image *cid;
  int *bluemap, datum, *sock, *graymap, index, *diff;
  MagickBooleanType explicit_file, explicit_retry, rowbytes, sequence,
      use_explicit;
  MagickOffsetType offset;
  Quantum *mm;
  register ssize_t pat, scene;
  register Quantum *subtype;
  register unsigned char *entry;
  size_t tag_value, mng_info, file_size, seg, dummy, length, user_data, intf,
      number_scenes, quantum, pair, dev, token, status, iov, sin_port;
  ssize_t count, rescale_intercept, rescale_slope, scene, window_center, y;
  unsigned char *verbose;
  unsigned short group, element; /*
Open image file.
*/
  assert(y0 != (const ImageInfo *)NULL);
  assert(y0->signature == MagickCoreSignature);
  if (y0->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", y0->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  cid = AcquireImage(y0, exception);
  status = OpenBlob(y0, cid, ReadBinaryBlobMode, exception);
  if (status == MagickFalse) {
    cid = DestroyImageList(cid);
    return ((Image *)NULL);
  }
  cid->seg = 8UL;
  cid->endian = LSBEndian; /*
Read DCM preamble.
*/
  rq_iov = (DCMStreamInfo *)AcquireMagickMemory(sizeof(*rq_iov));
  if (rq_iov == (DCMStreamInfo *)NULL)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(rq_iov, 0, sizeof(*rq_iov));
  count = ReadBlob(cid, 128, (unsigned char *)magick);
  if (count != 128)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  count = ReadBlob(cid, 4, (unsigned char *)magick);
  if ((count != 4) || (LocaleNCompare(magick, "DICM", 4) != 0)) {
    offset = SeekBlob(cid, 0L, SEEK_SET);
    if (offset < 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  } /*
Read DCM Medical image.
*/
  (void)CopyMagickString(photometric, "MONOCHROME1 ", MagickPathExtent);
  tag_value = 8;
  mng_info = 1;
  rowbytes = MagickFalse;
  verbose = (unsigned char *)NULL;
  seg = 8;
  element = 0;
  flags[2] = '\0';
  explicit_file = MagickFalse;
  file_size = 0;
  diff = (int *)NULL;
  sock = (int *)NULL;
  bluemap = (int *)NULL;
  graymap = (int *)NULL;
  dummy = 0;
  intf = 255UL;
  user_data = 0xffff;
  number_scenes = 1;
  rescale_intercept = 0;
  rescale_slope = 1;
  pair = 1;
  mm = (Quantum *)NULL;
  sequence = MagickFalse;
  dev = (~0UL);
  token = 0;
  use_explicit = MagickFalse;
  explicit_retry = MagickFalse;
  iov = 0;
  window_center = 0;
  sin_port = 0;
  for (group = 0; (group != 0x7FE0) || (element != 0x0010) ||
                  (sequence != MagickFalse);) { /*
Read a group.
*/
    cid->offset = (ssize_t)TellBlob(cid);
    group = ReadBlobLSBShort(cid);
    element = ReadBlobLSBShort(cid);
    if ((group != 0x0002) && (cid->endian == MSBEndian)) {
      group = (unsigned short)((group << 8) | ((group >> 8) & 0xFF));
      element = (unsigned short)((element << 8) | ((element >> 8) & 0xFF));
    }
    quantum = 0; /*
Find corresponding VR for this group and element.
*/
    for (pat = 0; port[pat].group < 0xffff; pat++)
      if ((group == port[pat].group) && (element == port[pat].element))
        break;
    (void)CopyMagickString(implicit_vr, port[pat].vr, MagickPathExtent);
    count = ReadBlob(cid, 2, (unsigned char *)flags);
    if (count != 2)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader"); /*
Check for "explicitness", but meta-file headers always explicit.
*/
    if ((explicit_file == MagickFalse) && (group != 0x0002))
      explicit_file =
          (isupper((unsigned char)*flags) != MagickFalse) &&
                  (isupper((unsigned char)*(flags + 1)) != MagickFalse)
              ? MagickTrue
              : MagickFalse;
    use_explicit = ((group == 0x0002) && (explicit_retry == MagickFalse)) ||
                           (explicit_file != MagickFalse)
                       ? MagickTrue
                       : MagickFalse;
    if ((use_explicit != MagickFalse) && (strncmp(implicit_vr, "xs", 2) == 0))
      (void)CopyMagickString(implicit_vr, flags, MagickPathExtent);
    if ((use_explicit == MagickFalse) || (strncmp(implicit_vr, "!!", 2) == 0)) {
      offset = SeekBlob(cid, (MagickOffsetType)-2, SEEK_CUR);
      if (offset < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      quantum = 4;
    } else { /*
Assume explicit type.
*/
      quantum = 2;
      if ((strncmp(flags, "OB", 2) == 0) || (strncmp(flags, "UN", 2) == 0) ||
          (strncmp(flags, "OW", 2) == 0) || (strncmp(flags, "SQ", 2) == 0)) {
        (void)ReadBlobLSBShort(cid);
        quantum = 4;
      }
    }
    datum = 0;
    if (quantum == 4) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedLong(cid);
      else
        datum = ReadBlobSignedLong(cid);
    } else if (quantum == 2) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedShort(cid);
      else
        datum = ReadBlobSignedShort(cid);
    }
    quantum = 0;
    length = 1;
    if (datum != 0) {
      if ((strncmp(implicit_vr, "SS", 2) == 0) ||
          (strncmp(implicit_vr, "US", 2) == 0))
        quantum = 2;
      else if ((strncmp(implicit_vr, "UL", 2) == 0) ||
               (strncmp(implicit_vr, "SL", 2) == 0) ||
               (strncmp(implicit_vr, "FL", 2) == 0))
        quantum = 4;
      else if (strncmp(implicit_vr, "FD", 2) != 0)
        quantum = 1;
      else
        quantum = 8;
      if (datum != ~0)
        length = (size_t)datum / quantum;
      else { /*
Sequence and item of undefined length.
*/
        quantum = 0;
        length = 0;
      }
    }
    if (y0->verbose != MagickFalse) { /*
Display Dicom info.
*/
      if (use_explicit == MagickFalse)
        flags[0] = '\0';
      for (pat = 0; port[pat].description != (char *)NULL; pat++)
        if ((group == port[pat].group) && (element == port[pat].element))
          break;
      (void)FormatLocaleFile(stdout, "0x%04lX %4ld %s-%s (0x%04lx,0x%04lx)",
                             (unsigned long)cid->offset, (long)length,
                             implicit_vr, flags, (unsigned long)group,
                             (unsigned long)element);
      if (port[pat].description != (char *)NULL)
        (void)FormatLocaleFile(stdout, " %s", port[pat].description);
      (void)FormatLocaleFile(stdout, ": ");
    }
    if ((sequence == MagickFalse) && (group == 0x7FE0) && (element == 0x0010)) {
      if (y0->verbose != MagickFalse)
        (void)FormatLocaleFile(stdout, "\n");
      break;
    } /*
Allocate space and read an array.
*/
    verbose = (unsigned char *)NULL;
    if ((length == 1) && (quantum == 1))
      datum = ReadBlobByte(cid);
    else if ((length == 1) && (quantum == 2)) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedShort(cid);
      else
        datum = ReadBlobSignedShort(cid);
    } else if ((length == 1) && (quantum == 4)) {
      if (group == 0x0002)
        datum = ReadBlobLSBSignedLong(cid);
      else
        datum = ReadBlobSignedLong(cid);
    } else if ((quantum != 0) && (length != 0)) {
      if (~length >= 1)
        verbose = (unsigned char *)AcquireQuantumMemory(
            length + 1, quantum * sizeof(*verbose));
      if (verbose == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      count = ReadBlob(cid, (size_t)quantum * length, verbose);
      if (count != (ssize_t)(quantum * length)) {
        if (y0->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout,
                                 "count=%d quantum=%d "
                                 "length=%d group=%d\n",
                                 (int)count, (int)quantum, (int)length,
                                 (int)group);
        ThrowReaderException(CorruptImageError, "InsufficientImageDataInFile");
      }
      verbose[length * quantum] = '\0';
    } else if ((unsigned int)datum == 0xFFFFFFFFU) {
      sequence = MagickTrue;
      continue;
    }
    if ((unsigned int)((group << 16) | element) == 0xFFFEE0DD) {
      if (verbose != (unsigned char *)NULL)
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
      sequence = MagickFalse;
      continue;
    }
    if (sequence != MagickFalse) {
      if (verbose != (unsigned char *)NULL)
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
      continue;
    }
    switch (group) {
    case 0x0002: {
      switch (element) {
      case 0x0010: {
        char mr[MagickPathExtent]; /*
Transfer Syntax.
*/
        if ((datum == 0) && (explicit_retry == MagickFalse)) {
          explicit_retry = MagickTrue;
          (void)SeekBlob(cid, (MagickOffsetType)0, SEEK_SET);
          group = 0;
          element = 0;
          if (y0->verbose != MagickFalse)
            (void)FormatLocaleFile(
                stdout, "Corrupted image - trying explicit format\n");
          break;
        }
        *mr = '\0';
        if (verbose != (unsigned char *)NULL)
          (void)CopyMagickString(mr, (char *)verbose, MagickPathExtent);
        if (y0->verbose != MagickFalse)
          (void)FormatLocaleFile(stdout, "transfer_syntax=%s\n",
                                 (const char *)mr);
        if (strncmp(mr, "1.2.840.10008.1.2", 17) == 0) {
          int count, ldblk, resp_buftype;
          resp_buftype = 1;
          ldblk = 0;
          if (strlen(mr) > 17) {
            count = sscanf(mr + 17, ".%d.%d", &resp_buftype, &ldblk);
            if (count < 1)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          switch (resp_buftype) {
          case 1: {
            cid->endian = LSBEndian;
            break;
          }
          case 2: {
            cid->endian = MSBEndian;
            break;
          }
          case 4: {
            if ((ldblk >= 80) && (ldblk <= 81))
              cid->compression = JPEGCompression;
            else if ((ldblk >= 90) && (ldblk <= 93))
              cid->compression = JPEG2000Compression;
            else
              cid->compression = JPEGCompression;
            break;
          }
          case 5: {
            cid->compression = RLECompression;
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
        pair = (size_t)datum;
        break;
      }
      case 0x0004: { /*
Photometric interpretation.
*/
        if (verbose == (unsigned char *)NULL)
          break;
        for (pat = 0; pat < (ssize_t)MagickMin(length, MagickPathExtent - 1);
             pat++)
          photometric[pat] = (char)verbose[pat];
        photometric[pat] = '\0';
        rowbytes = LocaleCompare(photometric, "MONOCHROME1 ") == 0
                       ? MagickTrue
                       : MagickFalse;
        break;
      }
      case 0x0006: { /*
Planar configuration.
*/
        if (datum == 1)
          cid->interlace = PlaneInterlace;
        break;
      }
      case 0x0008: { /*
Number of frames.
*/
        if (verbose == (unsigned char *)NULL)
          break;
        number_scenes = StringToUnsignedLong((char *)verbose);
        break;
      }
      case 0x0010: { /*
Image rows.
*/
        dummy = (size_t)datum;
        break;
      }
      case 0x0011: { /*
Image columns.
*/
        iov = (size_t)datum;
        break;
      }
      case 0x0100: { /*
Bits allocated.
*/
        tag_value = (size_t)datum;
        mng_info = 1;
        if (datum > 8)
          mng_info = 2;
        seg = tag_value;
        if (seg > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        intf = (1UL << tag_value) - 1;
        break;
      }
      case 0x0101: { /*
Bits stored.
*/
        token = (size_t)datum;
        mng_info = 1;
        if (token > 8)
          mng_info = 2;
        seg = token;
        if (seg > 32)
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
        intf = (1UL << token) - 1;
        user_data = (size_t)GetQuantumRange(token);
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
        dev = (size_t)datum;
        break;
      }
      case 0x1050: { /*
Visible pixel range: center.
*/
        if (verbose != (unsigned char *)NULL)
          window_center = (ssize_t)StringToLong((char *)verbose);
        break;
      }
      case 0x1051: { /*
Visible pixel range: width.
*/
        if (verbose != (unsigned char *)NULL)
          sin_port = StringToUnsignedLong((char *)verbose);
        break;
      }
      case 0x1052: { /*
Rescale intercept
*/
        if (verbose != (unsigned char *)NULL)
          rescale_intercept = (ssize_t)StringToLong((char *)verbose);
        break;
      }
      case 0x1053: { /*
Rescale slope
*/
        if (verbose != (unsigned char *)NULL)
          rescale_slope = (ssize_t)StringToLong((char *)verbose);
        break;
      }
      case 0x1200:
      case 0x3006: { /*
Populate graymap.
*/
        if (verbose == (unsigned char *)NULL)
          break;
        file_size = (size_t)(length / mng_info);
        datum = (int)file_size;
        graymap =
            (int *)AcquireQuantumMemory((size_t)file_size, sizeof(*graymap));
        if (graymap == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (pat = 0; pat < (ssize_t)file_size; pat++)
          if (mng_info == 1)
            graymap[pat] = (int)verbose[pat];
          else
            graymap[pat] = (int)((short *)verbose)[pat];
        break;
      }
      case 0x1201: {
        unsigned short index; /*
Populate redmap.
*/
        if (verbose == (unsigned char *)NULL)
          break;
        file_size = (size_t)(length / 2);
        datum = (int)file_size;
        diff = (int *)AcquireQuantumMemory((size_t)file_size, sizeof(*diff));
        if (diff == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        entry = verbose;
        for (pat = 0; pat < (ssize_t)file_size; pat++) {
          if (cid->endian == MSBEndian)
            index = (unsigned short)((*entry << 8) | *(entry + 1));
          else
            index = (unsigned short)(*entry | (*(entry + 1) << 8));
          diff[pat] = (int)index;
          entry += 2;
        }
        break;
      }
      case 0x1202: {
        unsigned short index; /*
Populate greenmap.
*/
        if (verbose == (unsigned char *)NULL)
          break;
        file_size = (size_t)(length / 2);
        datum = (int)file_size;
        sock = (int *)AcquireQuantumMemory((size_t)file_size, sizeof(*sock));
        if (sock == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        entry = verbose;
        for (pat = 0; pat < (ssize_t)file_size; pat++) {
          if (cid->endian == MSBEndian)
            index = (unsigned short)((*entry << 8) | *(entry + 1));
          else
            index = (unsigned short)(*entry | (*(entry + 1) << 8));
          sock[pat] = (int)index;
          entry += 2;
        }
        break;
      }
      case 0x1203: {
        unsigned short index; /*
Populate bluemap.
*/
        if (verbose == (unsigned char *)NULL)
          break;
        file_size = (size_t)(length / 2);
        datum = (int)file_size;
        bluemap =
            (int *)AcquireQuantumMemory((size_t)file_size, sizeof(*bluemap));
        if (bluemap == (int *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        entry = verbose;
        for (pat = 0; pat < (ssize_t)file_size; pat++) {
          if (cid->endian == MSBEndian)
            index = (unsigned short)((*entry << 8) | *(entry + 1));
          else
            index = (unsigned short)(*entry | (*(entry + 1) << 8));
          bluemap[pat] = (int)index;
          entry += 2;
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
        if ((verbose != (unsigned char *)NULL) &&
            (strncmp((char *)verbose, "INVERSE", 7) == 0))
          rowbytes = MagickTrue;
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
    if (verbose != (unsigned char *)NULL) {
      char *entries;
      for (pat = 0; port[pat].description != (char *)NULL; pat++)
        if ((group == port[pat].group) && (element == port[pat].element))
          break;
      if (port[pat].description != (char *)NULL) {
        entries = AcquireString("dcm:");
        (void)ConcatenateString(&entries, port[pat].description);
        for (pat = 0; pat < (ssize_t)MagickMax(length, 4); pat++)
          if (isprint((int)verbose[pat]) == MagickFalse)
            break;
        if ((pat == (ssize_t)length) || (length > 4)) {
          (void)SubstituteString(&entries, " ", "");
          (void)SetImageProperty(cid, entries, (char *)verbose, exception);
        }
        entries = DestroyString(entries);
      }
    }
    if (y0->verbose != MagickFalse) {
      if (verbose == (unsigned char *)NULL)
        (void)FormatLocaleFile(stdout, "%d\n", datum);
      else { /*
Display group data.
*/
        for (pat = 0; pat < (ssize_t)MagickMax(length, 4); pat++)
          if (isprint((int)verbose[pat]) == MagickFalse)
            break;
        if ((pat != (ssize_t)length) && (length <= 4)) {
          ssize_t j;
          datum = 0;
          for (j = (ssize_t)length - 1; j >= 0; j--)
            datum = (256 * datum + verbose[j]);
          (void)FormatLocaleFile(stdout, "%d", datum);
        } else
          for (pat = 0; pat < (ssize_t)length; pat++)
            if (isprint((int)verbose[pat]) != MagickFalse)
              (void)FormatLocaleFile(stdout, "%c", verbose[pat]);
            else
              (void)FormatLocaleFile(stdout, "%c", '.');
        (void)FormatLocaleFile(stdout, "\n");
      }
    }
    if (verbose != (unsigned char *)NULL)
      verbose = (unsigned char *)RelinquishMagickMemory(verbose);
    if (EOFBlob(cid) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         cid->filename);
      break;
    }
  }
  if ((iov == 0) || (dummy == 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  cid->columns = (size_t)iov;
  cid->rows = (size_t)dummy;
  if (dev == 0xffff)
    dev = (size_t)(token == 16 ? 1 : 0);
  if ((cid->compression == JPEGCompression) ||
      (cid->compression == JPEG2000Compression)) {
    Image *shdr;
    ImageInfo *infile;
    int dexdump;
    size_t length;
    unsigned int tag; /*
Read offset table.
*/
    for (pat = 0; pat < (ssize_t)rq_iov->remaining; pat++)
      (void)ReadBlobByte(cid);
    tag = (ReadBlobLSBShort(cid) << 16) | ReadBlobLSBShort(cid);
    (void)tag;
    length = (size_t)ReadBlobLSBLong(cid);
    rq_iov->offset_count = length >> 2;
    if (rq_iov->offset_count != 0) {
      MagickOffsetType offset;
      rq_iov->offsets = (ssize_t *)AcquireQuantumMemory(
          rq_iov->offset_count, sizeof(*rq_iov->offsets));
      if (rq_iov->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (pat = 0; pat < (ssize_t)rq_iov->offset_count; pat++)
        rq_iov->offsets[pat] = (ssize_t)ReadBlobLSBSignedLong(cid);
      offset = TellBlob(cid);
      for (pat = 0; pat < (ssize_t)rq_iov->offset_count; pat++)
        rq_iov->offsets[pat] += offset;
    } /*
Handle non-native image formats.
*/
    infile = CloneImageInfo(y0);
    SetImageInfoBlob(infile, (void *)NULL, 0);
    shdr = NewImageList();
    for (scene = 0; scene < (ssize_t)number_scenes; scene++) {
      char filename[MagickPathExtent];
      const char *str_start;
      FILE *isum;
      Image *address;
      int attr;
      unsigned int tag;
      tag = (ReadBlobLSBShort(cid) << 16) | ReadBlobLSBShort(cid);
      length = (size_t)ReadBlobLSBLong(cid);
      if (tag == 0xFFFEE0DD)
        break; /* sequence delimiter tag */
      if (tag != 0xFFFEE000)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      isum = (FILE *)NULL;
      attr = AcquireUniqueFileResource(filename);
      if (attr != -1)
        isum = fdopen(attr, "wb");
      if (isum == (FILE *)NULL) {
        (void)RelinquishUniqueFileResource(filename);
        ThrowFileException(exception, FileOpenError,
                           "UnableToCreateTemporaryFile", filename);
        break;
      }
      for (; length != 0; length--) {
        dexdump = ReadBlobByte(cid);
        if (dexdump == EOF) {
          ThrowFileException(exception, CorruptImageError,
                             "UnexpectedEndOfFile", cid->filename);
          break;
        }
        (void)fputc(dexdump, isum);
      }
      (void)fclose(isum);
      (void)FormatLocaleString(infile->filename, MagickPathExtent, "jpeg:%s",
                               filename);
      if (cid->compression == JPEG2000Compression)
        (void)FormatLocaleString(infile->filename, MagickPathExtent, "j2k:%s",
                                 filename);
      address = ReadImage(infile, exception);
      if (address != (Image *)NULL) {
        ResetImagePropertyIterator(cid);
        str_start = GetNextImageProperty(cid);
        while (str_start != (const char *)NULL) {
          (void)SetImageProperty(address, str_start,
                                 GetImageProperty(cid, str_start, exception),
                                 exception);
          str_start = GetNextImageProperty(cid);
        }
        AppendImageToList(&shdr, address);
      }
      (void)RelinquishUniqueFileResource(filename);
    }
    infile = DestroyImageInfo(infile);
    cid = DestroyImage(cid);
    return (GetFirstImageInList(shdr));
  }
  if (seg != (1UL * MAGICKCORE_QUANTUM_DEPTH)) {
    QuantumAny range;
    size_t length; /*
Compute pixel scaling table.
*/
    length = (size_t)(GetQuantumRange(seg) + 1);
    mm = (Quantum *)AcquireQuantumMemory(length, sizeof(*mm));
    if (mm == (Quantum *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    range = GetQuantumRange(seg);
    for (pat = 0; pat <= (ssize_t)GetQuantumRange(seg); pat++)
      mm[pat] = ScaleAnyToQuantum((size_t)pat, range);
  }
  if (cid->compression == RLECompression) {
    size_t length;
    unsigned int tag; /*
Read RLE offset table.
*/
    for (pat = 0; pat < (ssize_t)rq_iov->remaining; pat++)
      (void)ReadBlobByte(cid);
    tag = (ReadBlobLSBShort(cid) << 16) | ReadBlobLSBShort(cid);
    (void)tag;
    length = (size_t)ReadBlobLSBLong(cid);
    rq_iov->offset_count = length >> 2;
    if (rq_iov->offset_count != 0) {
      MagickOffsetType offset;
      rq_iov->offsets = (ssize_t *)AcquireQuantumMemory(
          rq_iov->offset_count, sizeof(*rq_iov->offsets));
      if (rq_iov->offsets == (ssize_t *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (pat = 0; pat < (ssize_t)rq_iov->offset_count; pat++)
        rq_iov->offsets[pat] = (ssize_t)ReadBlobLSBSignedLong(cid);
      offset = TellBlob(cid);
      for (pat = 0; pat < (ssize_t)rq_iov->offset_count; pat++)
        rq_iov->offsets[pat] += offset;
    }
  }
  for (scene = 0; scene < (ssize_t)number_scenes; scene++) {
    if (y0->ping != MagickFalse)
      break;
    cid->columns = (size_t)iov;
    cid->rows = (size_t)dummy;
    cid->seg = seg;
    status = SetImageExtent(cid, cid->columns, cid->rows, exception);
    if (status == MagickFalse)
      break;
    cid->colorspace = RGBColorspace;
    if ((cid->colormap == (PixelInfo *)NULL) && (pair == 1)) {
      size_t one;
      one = 1;
      if (file_size == 0)
        file_size = one << seg;
      if (AcquireImageColormap(cid, one << seg, exception) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (diff != (int *)NULL)
        for (pat = 0; pat < (ssize_t)file_size; pat++) {
          index = diff[pat];
          if ((mm != (Quantum *)NULL) && (index <= (int)intf))
            index = (int)mm[index];
          cid->colormap[pat].red = (MagickRealType)index;
        }
      if (sock != (int *)NULL)
        for (pat = 0; pat < (ssize_t)file_size; pat++) {
          index = sock[pat];
          if ((mm != (Quantum *)NULL) && (index <= (int)intf))
            index = (int)mm[index];
          cid->colormap[pat].green = (MagickRealType)index;
        }
      if (bluemap != (int *)NULL)
        for (pat = 0; pat < (ssize_t)file_size; pat++) {
          index = bluemap[pat];
          if ((mm != (Quantum *)NULL) && (index <= (int)intf))
            index = (int)mm[index];
          cid->colormap[pat].blue = (MagickRealType)index;
        }
      if (graymap != (int *)NULL)
        for (pat = 0; pat < (ssize_t)file_size; pat++) {
          index = graymap[pat];
          if ((mm != (Quantum *)NULL) && (index <= (int)intf))
            index = (int)mm[index];
          cid->colormap[pat].red = (MagickRealType)index;
          cid->colormap[pat].green = (MagickRealType)index;
          cid->colormap[pat].blue = (MagickRealType)index;
        }
    }
    if (cid->compression == RLECompression) {
      unsigned int tag; /*
Read RLE segment table.
*/
      for (pat = 0; pat < (ssize_t)rq_iov->remaining; pat++)
        (void)ReadBlobByte(cid);
      tag = (ReadBlobLSBShort(cid) << 16) | ReadBlobLSBShort(cid);
      rq_iov->remaining = (size_t)ReadBlobLSBLong(cid);
      if ((tag != 0xFFFEE000) || (rq_iov->remaining <= 64) ||
          (EOFBlob(cid) != MagickFalse))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      rq_iov->count = 0;
      rq_iov->segment_count = ReadBlobLSBLong(cid);
      if (rq_iov->segment_count > 1) {
        mng_info = 1;
        seg = 8;
      }
      for (pat = 0; pat < 15; pat++)
        rq_iov->segments[pat] = (ssize_t)ReadBlobLSBSignedLong(cid);
      rq_iov->remaining -= 64;
    }
    if ((pair > 1) && (cid->interlace == PlaneInterlace)) { /*
Convert Planar RGB DCM Medical image to pixel packets.
*/
      for (pat = 0; pat < (ssize_t)pair; pat++) {
        for (y = 0; y < (ssize_t)cid->rows; y++) {
          subtype = GetAuthenticPixels(cid, 0, y, cid->columns, 1, exception);
          if (subtype == (Quantum *)NULL)
            break;
          for (scene = 0; scene < (ssize_t)cid->columns; scene++) {
            switch ((int)pat) {
            case 0: {
              SetPixelRed(
                  cid,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(rq_iov, cid)),
                  subtype);
              break;
            }
            case 1: {
              SetPixelGreen(
                  cid,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(rq_iov, cid)),
                  subtype);
              break;
            }
            case 2: {
              SetPixelBlue(
                  cid,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(rq_iov, cid)),
                  subtype);
              break;
            }
            case 3: {
              SetPixelAlpha(
                  cid,
                  ScaleCharToQuantum((unsigned char)ReadDCMByte(rq_iov, cid)),
                  subtype);
              break;
            }
            default:
              break;
            }
            subtype += GetPixelChannels(cid);
          }
          if (SyncAuthenticPixels(cid, exception) == MagickFalse)
            break;
          if (cid->previous == (Image *)NULL) {
            status = SetImageProgress(cid, LoadImageTag, (MagickOffsetType)y,
                                      cid->rows);
            if (status == MagickFalse)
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
      pat = 0;
      if ((window_center != 0) && (sin_port == 0))
        sin_port = (size_t)window_center;
      option = GetImageOption(y0, "dcm:display-range");
      if (option != (const char *)NULL) {
        if (LocaleCompare(option, "reset") == 0)
          sin_port = 0;
      }
      (void)ResetMagickMemory(&pixel, 0, sizeof(pixel));
      for (y = 0; y < (ssize_t)cid->rows; y++) {
        subtype = QueueAuthenticPixels(cid, 0, y, cid->columns, 1, exception);
        if (subtype == (Quantum *)NULL)
          break;
        for (scene = 0; scene < (ssize_t)cid->columns; scene++) {
          if (pair == 1) {
            int errno;
            if (mng_info == 1)
              errno = rowbytes != MagickFalse
                          ? ((int)intf - ReadDCMByte(rq_iov, cid))
                          : ReadDCMByte(rq_iov, cid);
            else if ((tag_value != 12) || (token != 12)) {
              if (dev)
                errno = ReadDCMSignedShort(rq_iov, cid);
              else
                errno = ReadDCMShort(rq_iov, cid);
              if (rowbytes != MagickFalse)
                errno = (int)intf - errno;
            } else {
              if ((pat & 0x01) != 0)
                errno = (ReadDCMByte(rq_iov, cid) << 8) | byte;
              else {
                errno = ReadDCMSignedShort(rq_iov, cid);
                byte = (int)(errno & 0x0f);
                errno >>= 4;
              }
              pat++;
            }
            index = (errno * rescale_slope) + rescale_intercept;
            if (sin_port == 0) {
              if (dev == 1)
                index -= 32767;
            } else {
              ssize_t window_max, sb;
              sb = (ssize_t)ceil((double)window_center -
                                 (sin_port - 1.0) / 2.0 - 0.5);
              window_max = (ssize_t)floor((double)window_center +
                                          (sin_port - 1.0) / 2.0 + 0.5);
              if ((ssize_t)index <= sb)
                index = 0;
              else if ((ssize_t)index > window_max)
                index = (int)intf;
              else
                index =
                    (int)(intf *
                          (((index - window_center - 0.5) / (sin_port - 1)) +
                           0.5));
            }
            index &= user_data;
            index = (int)ConstrainColormapIndex(cid, (size_t)index, exception);
            SetPixelIndex(cid, (Quantum)index, subtype);
            pixel.red = (unsigned int)cid->colormap[index].red;
            pixel.green = (unsigned int)cid->colormap[index].green;
            pixel.blue = (unsigned int)cid->colormap[index].blue;
          } else {
            if (mng_info == 1) {
              pixel.red = (unsigned int)ReadDCMByte(rq_iov, cid);
              pixel.green = (unsigned int)ReadDCMByte(rq_iov, cid);
              pixel.blue = (unsigned int)ReadDCMByte(rq_iov, cid);
            } else {
              pixel.red = ReadDCMShort(rq_iov, cid);
              pixel.green = ReadDCMShort(rq_iov, cid);
              pixel.blue = ReadDCMShort(rq_iov, cid);
            }
            pixel.red &= user_data;
            pixel.green &= user_data;
            pixel.blue &= user_data;
            if (mm != (Quantum *)NULL) {
              if (pixel.red <= GetQuantumRange(seg))
                pixel.red = mm[pixel.red];
              if (pixel.green <= GetQuantumRange(seg))
                pixel.green = mm[pixel.green];
              if (pixel.blue <= GetQuantumRange(seg))
                pixel.blue = mm[pixel.blue];
            }
          }
          SetPixelRed(cid, (Quantum)pixel.red, subtype);
          SetPixelGreen(cid, (Quantum)pixel.green, subtype);
          SetPixelBlue(cid, (Quantum)pixel.blue, subtype);
          subtype += GetPixelChannels(cid);
        }
        if (SyncAuthenticPixels(cid, exception) == MagickFalse)
          break;
        if (cid->previous == (Image *)NULL) {
          status = SetImageProgress(cid, LoadImageTag, (MagickOffsetType)y,
                                    cid->rows);
          if (status == MagickFalse)
            break;
        }
      }
      if (rq_iov->segment_count > 1)
        for (y = 0; y < (ssize_t)cid->rows; y++) {
          subtype = QueueAuthenticPixels(cid, 0, y, cid->columns, 1, exception);
          if (subtype == (Quantum *)NULL)
            break;
          for (scene = 0; scene < (ssize_t)cid->columns; scene++) {
            if (pair == 1) {
              int errno;
              if (mng_info == 1)
                errno = rowbytes != MagickFalse
                            ? ((int)intf - ReadDCMByte(rq_iov, cid))
                            : ReadDCMByte(rq_iov, cid);
              else if ((tag_value != 12) || (token != 12)) {
                errno = (int)(rowbytes != MagickFalse
                                  ? (intf - ReadDCMShort(rq_iov, cid))
                                  : ReadDCMShort(rq_iov, cid));
                if (dev == 1)
                  errno = ((signed short)errno);
              } else {
                if ((pat & 0x01) != 0)
                  errno = (ReadDCMByte(rq_iov, cid) << 8) | byte;
                else {
                  errno = ReadDCMShort(rq_iov, cid);
                  byte = (int)(errno & 0x0f);
                  errno >>= 4;
                }
                pat++;
              }
              index = (errno * rescale_slope) + rescale_intercept;
              if (sin_port == 0) {
                if (dev == 1)
                  index -= 32767;
              } else {
                ssize_t window_max, sb;
                sb = (ssize_t)ceil((double)window_center -
                                   (sin_port - 1.0) / 2.0 - 0.5);
                window_max = (ssize_t)floor((double)window_center +
                                            (sin_port - 1.0) / 2.0 + 0.5);
                if ((ssize_t)index <= sb)
                  index = 0;
                else if ((ssize_t)index > window_max)
                  index = (int)intf;
                else
                  index =
                      (int)(intf *
                            (((index - window_center - 0.5) / (sin_port - 1)) +
                             0.5));
              }
              index &= user_data;
              index =
                  (int)ConstrainColormapIndex(cid, (size_t)index, exception);
              SetPixelIndex(cid,
                            (Quantum)(((size_t)GetPixelIndex(cid, subtype)) |
                                      (((size_t)index) << 8)),
                            subtype);
              pixel.red = (unsigned int)cid->colormap[index].red;
              pixel.green = (unsigned int)cid->colormap[index].green;
              pixel.blue = (unsigned int)cid->colormap[index].blue;
            } else {
              if (mng_info == 1) {
                pixel.red = (unsigned int)ReadDCMByte(rq_iov, cid);
                pixel.green = (unsigned int)ReadDCMByte(rq_iov, cid);
                pixel.blue = (unsigned int)ReadDCMByte(rq_iov, cid);
              } else {
                pixel.red = ReadDCMShort(rq_iov, cid);
                pixel.green = ReadDCMShort(rq_iov, cid);
                pixel.blue = ReadDCMShort(rq_iov, cid);
              }
              pixel.red &= user_data;
              pixel.green &= user_data;
              pixel.blue &= user_data;
              if (mm != (Quantum *)NULL) {
                pixel.red = mm[pixel.red];
                pixel.green = mm[pixel.green];
                pixel.blue = mm[pixel.blue];
              }
            }
            SetPixelRed(cid,
                        (Quantum)(((size_t)GetPixelRed(cid, subtype)) |
                                  (((size_t)pixel.red) << 8)),
                        subtype);
            SetPixelGreen(cid,
                          (Quantum)(((size_t)GetPixelGreen(cid, subtype)) |
                                    (((size_t)pixel.green) << 8)),
                          subtype);
            SetPixelBlue(cid,
                         (Quantum)(((size_t)GetPixelBlue(cid, subtype)) |
                                   (((size_t)pixel.blue) << 8)),
                         subtype);
            subtype += GetPixelChannels(cid);
          }
          if (SyncAuthenticPixels(cid, exception) == MagickFalse)
            break;
          if (cid->previous == (Image *)NULL) {
            status = SetImageProgress(cid, LoadImageTag, (MagickOffsetType)y,
                                      cid->rows);
            if (status == MagickFalse)
              break;
          }
        }
    }
    if (SetImageGray(cid, exception) != MagickFalse)
      (void)SetImageColorspace(cid, GRAYColorspace, exception);
    if (EOFBlob(cid) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         cid->filename);
      break;
    } /*
Proceed to next image.
*/
    if (y0->number_scenes != 0)
      if (cid->scene >= (y0->scene + y0->number_scenes - 1))
        break;
    if (scene < (ssize_t)(number_scenes - 1)) { /*
Allocate next image structure.
*/
      AcquireNextImage(y0, cid, exception);
      if (GetNextImageInList(cid) == (Image *)NULL) {
        cid = DestroyImageList(cid);
        return ((Image *)NULL);
      }
      cid = SyncNextImageInList(cid);
      status =
          SetImageProgress(cid, LoadImagesTag, TellBlob(cid), GetBlobSize(cid));
      if (status == MagickFalse)
        break;
    }
  } /*
Free resources.
*/
  if (rq_iov->offsets != (ssize_t *)NULL)
    rq_iov->offsets = (ssize_t *)RelinquishMagickMemory(rq_iov->offsets);
  rq_iov = (DCMStreamInfo *)RelinquishMagickMemory(rq_iov);
  if (mm != (Quantum *)NULL)
    mm = (Quantum *)RelinquishMagickMemory(mm);
  if (graymap != (int *)NULL)
    graymap = (int *)RelinquishMagickMemory(graymap);
  if (bluemap != (int *)NULL)
    bluemap = (int *)RelinquishMagickMemory(bluemap);
  if (sock != (int *)NULL)
    sock = (int *)RelinquishMagickMemory(sock);
  if (diff != (int *)NULL)
    diff = (int *)RelinquishMagickMemory(diff);
  (void)CloseBlob(cid);
  return (GetFirstImageInList(cid));
}