static Image *ReadPWPImage(const ImageInfo *pos, ExceptionInfo *exception) {
  FILE *intf;
  Image *image, *uid, *zalloc;
  ImageInfo *rm;
  int f, unique_file;
  MagickBooleanType bp;
  register Image *p;
  register ssize_t i;
  size_t sdb_parent, length;
  ssize_t count;
  unsigned char stack[MaxTextExtent]; /*
Open image file.
*/
  assert(pos != (const ImageInfo *)NULL);
  assert(pos->signature == MagickSignature);
  if (pos->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", pos->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickSignature);
  zalloc = AcquireImage(pos);
  image = zalloc;
  bp = OpenBlob(pos, zalloc, ReadBinaryBlobMode, exception);
  if (bp == MagickFalse)
    return ((Image *)NULL);
  count = ReadBlob(zalloc, 5, stack);
  if ((count != 5) || (LocaleNCompare((char *)stack, "SFW95", 5) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  rm = CloneImageInfo(pos);
  (void)SetImageInfoProgressMonitor(rm, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(rm, (void *)NULL, 0);
  unique_file = AcquireUniqueFileResource(rm->filename);
  for (;;) {
    for (f = ReadBlobByte(zalloc); f != EOF; f = ReadBlobByte(zalloc)) {
      for (i = 0; i < 17; i++)
        stack[i] = stack[i + 1];
      stack[17] = (unsigned char)f;
      if (LocaleNCompare((char *)(stack + 12), "SFW94A", 6) == 0)
        break;
    }
    if (f == EOF)
      break;
    if (LocaleNCompare((char *)(stack + 12), "SFW94A", 6) != 0) {
      (void)RelinquishUniqueFileResource(rm->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    } /*
Dump SFW image to a temporary file.
*/
    intf = (FILE *)NULL;
    if (unique_file != -1)
      intf = fdopen(unique_file, "wb");
    if ((unique_file == -1) || (intf == (FILE *)NULL)) {
      (void)RelinquishUniqueFileResource(rm->filename);
      ThrowFileException(exception, FileOpenError, "UnableToWriteFile",
                         image->filename);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
    length = fwrite("SFW94A", 1, 6, intf);
    (void)length;
    sdb_parent = 65535UL * stack[2] + 256L * stack[1] + stack[0];
    for (i = 0; i < (ssize_t)sdb_parent; i++) {
      f = ReadBlobByte(zalloc);
      (void)fputc(f, intf);
    }
    (void)fclose(intf);
    uid = ReadImage(rm, exception);
    if (uid == (Image *)NULL)
      break;
    (void)FormatLocaleString(uid->filename, MaxTextExtent, "slide_%02ld.sfw",
                             (long)uid->scene);
    if (image == (Image *)NULL)
      image = uid;
    else { /*
Link image into image list.
*/
      for (p = image; p->next != (Image *)NULL; p = GetNextImageInList(p))
        ;
      uid->previous = p;
      uid->scene = p->scene + 1;
      p->next = uid;
    }
    if (pos->number_scenes != 0)
      if (uid->scene >= (pos->scene + pos->number_scenes - 1))
        break;
    bp = SetImageProgress(image, LoadImagesTag, TellBlob(zalloc),
                          GetBlobSize(zalloc));
    if (bp == MagickFalse)
      break;
  }
  if (unique_file != -1)
    (void)close(unique_file);
  (void)RelinquishUniqueFileResource(rm->filename);
  rm = DestroyImageInfo(rm);
  (void)CloseBlob(zalloc);
  zalloc = DestroyImage(zalloc);
  if (EOFBlob(image) != MagickFalse) {
    char *message;
    message = GetExceptionMessage(errno);
    (void)ThrowMagickException(exception, GetMagickModule(), CorruptImageError,
                               "UnexpectedEndOfFile", "`%s': %s",
                               image->filename, message);
    message = DestroyString(message);
  }
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}