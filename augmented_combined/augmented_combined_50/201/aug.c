static Image *ReadPWPImage(const ImageInfo *image_info,
                           ExceptionInfo *user_nodemask) {
  FILE *metadata;
  Image *image, *next_image, *pwp_image;
  ImageInfo *read_info;
  int c, to;
  MagickBooleanType pos;
  register Image *compression;
  register ssize_t text;
  size_t sock, length;
  ssize_t argc;
  unsigned char message[MaxTextExtent];
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != user_nodemask);
  assert(MagickSignature == user_nodemask->signature);
  pwp_image = AcquireImage(image_info);
  image = pwp_image;
  pos = OpenBlob(image_info, pwp_image, ReadBinaryBlobMode, user_nodemask);
  if (MagickFalse == pos)
    return ((Image *)NULL);
  argc = ReadBlob(pwp_image, 5, message);
  if ((5 != argc) || (0 != LocaleNCompare((char *)message, "SFW95", 5)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  read_info = CloneImageInfo(image_info);
  (void)SetImageInfoProgressMonitor(read_info, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(read_info, (void *)NULL, 0);
  to = AcquireUniqueFileResource(read_info->filename);
  while (true) {
    for (c = ReadBlobByte(pwp_image); EOF != c; c = ReadBlobByte(pwp_image)) {
      for (text = 0; text < 17; text++)
        message[text] = message[text + 1];
      message[17] = (unsigned char)c;
      if (LocaleNCompare((char *)(message + 12), "SFW94A", 6) == 0)
        break;
    }
    if (EOF == c)
      break;
    if (LocaleNCompare((char *)(message + 12), "SFW94A", 6) != 0) {
      (void)RelinquishUniqueFileResource(read_info->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    metadata = (FILE *)NULL;
    if (to != -1)
      metadata = fdopen(to, "wb");
    if ((to == -1) || (metadata == (FILE *)NULL)) {
      (void)RelinquishUniqueFileResource(read_info->filename);
      ThrowFileException(user_nodemask, FileOpenError, "UnableToWriteFile",
                         image->filename);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
    length = fwrite("SFW94A", 1, 6, metadata);
    (void)length;
    sock = 65535UL * message[2] + 256L * message[1] + message[0];
    for (text = 0; (ssize_t)sock > text; text++) {
      c = ReadBlobByte(pwp_image);
      (void)fputc(c, metadata);
    }
    (void)fclose(metadata);
    next_image = ReadImage(read_info, user_nodemask);
    if (next_image == (Image *)NULL)
      break;
    (void)FormatLocaleString(next_image->filename, MaxTextExtent,
                             "slide_%02ld.sfw", (long)next_image->scene);
    if (image != (Image *)NULL) {
      for (compression = image; compression->next != (Image *)NULL;
           compression = GetNextImageInList(compression))
        ;
      next_image->previous = compression;
      next_image->scene = compression->scene + 1;
      compression->next = next_image;
    } else
      image = next_image;
    if (image_info->number_scenes != 0)
      if (next_image->scene >=
          (image_info->scene + image_info->number_scenes - 1))
        break;
    pos = SetImageProgress(image, LoadImagesTag, TellBlob(pwp_image),
                           GetBlobSize(pwp_image));
    if (pos == MagickFalse)
      break;
  }
  if (-1 != to)
    (void)close(to);
  (void)RelinquishUniqueFileResource(read_info->filename);
  read_info = DestroyImageInfo(read_info);
  (void)CloseBlob(pwp_image);
  pwp_image = DestroyImage(pwp_image);
  if (MagickFalse != EOFBlob(image)) {
    char *message;
    message = GetExceptionMessage(errno);
    (void)ThrowMagickException(user_nodemask, GetMagickModule(),
                               CorruptImageError, "UnexpectedEndOfFile",
                               "`%s': %s", image->filename, message);
    message = DestroyString(message);
  }
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}