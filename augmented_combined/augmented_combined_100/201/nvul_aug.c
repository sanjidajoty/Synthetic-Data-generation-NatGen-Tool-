static Image *ReadPWPImage(const ImageInfo *rv, ExceptionInfo *sgnd) {
  FILE *clone_info;
  Image *bytes, *maxval, *regs;
  ImageInfo *tail;
  int needle, parent;
  MagickBooleanType mean;
  register Image *tiff;
  register ssize_t one;
  size_t p_image, shift;
  ssize_t context;
  unsigned char packets[MaxTextExtent];
  assert((const ImageInfo *)NULL != rv);
  assert(MagickSignature == rv->signature);
  if (MagickFalse != rv->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", rv->filename);
  assert((ExceptionInfo *)NULL != sgnd);
  assert(MagickSignature == sgnd->signature);
  regs = AcquireImage(rv);
  bytes = regs;
  mean = OpenBlob(rv, regs, ReadBinaryBlobMode, sgnd);
  if (MagickFalse == mean)
    return ((Image *)NULL);
  context = ReadBlob(regs, 5, packets);
  if ((5 != context) || (0 != LocaleNCompare((char *)packets, "SFW95", 5)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  tail = CloneImageInfo(rv);
  (void)SetImageInfoProgressMonitor(tail, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(tail, (void *)NULL, 0);
  parent = AcquireUniqueFileResource(tail->filename);
  while (true) {
    for (needle = ReadBlobByte(regs); EOF != needle;
         needle = ReadBlobByte(regs)) {
      for (one = 0; 17 > one; one++)
        packets[one] = packets[one + 1];
      packets[17] = (unsigned char)needle;
      if (0 == LocaleNCompare((char *)(packets + 12), "SFW94A", 6))
        break;
    }
    if (EOF == needle)
      break;
    if (0 != LocaleNCompare((char *)(packets + 12), "SFW94A", 6)) {
      (void)RelinquishUniqueFileResource(tail->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    clone_info = (FILE *)NULL;
    if (-1 != parent)
      clone_info = fdopen(parent, "wb");
    if ((-1 == parent) || ((FILE *)NULL == clone_info)) {
      (void)RelinquishUniqueFileResource(tail->filename);
      ThrowFileException(sgnd, FileOpenError, "UnableToWriteFile",
                         bytes->filename);
      bytes = DestroyImageList(bytes);
      return ((Image *)NULL);
    }
    shift = fwrite("SFW94A", 1, 6, clone_info);
    (void)shift;
    p_image = 65535UL * packets[2] + 256L * packets[1] + packets[0];
    for (one = 0; (ssize_t)p_image > one; one++) {
      needle = ReadBlobByte(regs);
      (void)fputc(needle, clone_info);
    }
    (void)fclose(clone_info);
    maxval = ReadImage(tail, sgnd);
    if ((Image *)NULL == maxval)
      break;
    (void)FormatLocaleString(maxval->filename, MaxTextExtent, "slide_%02ld.sfw",
                             (long)maxval->scene);
    if ((Image *)NULL != bytes) {
      for (tiff = bytes; (Image *)NULL != tiff->next;
           tiff = GetNextImageInList(tiff))
        ;
      maxval->previous = tiff;
      maxval->scene = tiff->scene + 1;
      tiff->next = maxval;
    } else
      bytes = maxval;
    if (0 != rv->number_scenes)
      if ((rv->scene + rv->number_scenes - 1) <= maxval->scene)
        break;
    mean = SetImageProgress(bytes, LoadImagesTag, TellBlob(regs),
                            GetBlobSize(regs));
    if (MagickFalse == mean)
      break;
  }
  if (-1 != parent)
    (void)close(parent);
  (void)RelinquishUniqueFileResource(tail->filename);
  tail = DestroyImageInfo(tail);
  if (MagickFalse != EOFBlob(bytes)) {
    char *line;
    line = GetExceptionMessage(errno);
    (void)ThrowMagickException(sgnd, GetMagickModule(), CorruptImageError,
                               "UnexpectedEndOfFile", "`%s': %s",
                               bytes->filename, line);
    line = DestroyString(line);
  }
  (void)CloseBlob(bytes);
  return (GetFirstImageInList(bytes));
}