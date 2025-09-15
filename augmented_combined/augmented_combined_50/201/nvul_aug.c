static Image *ReadPWPImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  FILE *file;
  Image *image, *passwd, *sv;
  ImageInfo *resp;
  int next_in, unique_file;
  MagickBooleanType output;
  register Image *p;
  register ssize_t nibble;
  size_t client, resp_buftype;
  ssize_t count;
  unsigned char magick[MaxTextExtent];
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  sv = AcquireImage(image_info);
  image = sv;
  output = OpenBlob(image_info, sv, ReadBinaryBlobMode, exception);
  if (MagickFalse == output)
    return ((Image *)NULL);
  count = ReadBlob(sv, 5, magick);
  if ((5 != count) || (0 != LocaleNCompare((char *)magick, "SFW95", 5)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  resp = CloneImageInfo(image_info);
  (void)SetImageInfoProgressMonitor(resp, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(resp, (void *)NULL, 0);
  unique_file = AcquireUniqueFileResource(resp->filename);
  while (true) {
    for (next_in = ReadBlobByte(sv); EOF != next_in;
         next_in = ReadBlobByte(sv)) {
      for (nibble = 0; nibble < 17; nibble++)
        magick[nibble] = magick[nibble + 1];
      magick[17] = (unsigned char)next_in;
      if (LocaleNCompare((char *)(magick + 12), "SFW94A", 6) == 0)
        break;
    }
    if (EOF == next_in)
      break;
    if (LocaleNCompare((char *)(magick + 12), "SFW94A", 6) != 0) {
      (void)RelinquishUniqueFileResource(resp->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    file = (FILE *)NULL;
    if (unique_file != -1)
      file = fdopen(unique_file, "wb");
    if ((unique_file == -1) || (file == (FILE *)NULL)) {
      (void)RelinquishUniqueFileResource(resp->filename);
      ThrowFileException(exception, FileOpenError, "UnableToWriteFile",
                         image->filename);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
    resp_buftype = fwrite("SFW94A", 1, 6, file);
    (void)resp_buftype;
    client = 65535UL * magick[2] + 256L * magick[1] + magick[0];
    for (nibble = 0; (ssize_t)client > nibble; nibble++) {
      next_in = ReadBlobByte(sv);
      (void)fputc(next_in, file);
    }
    (void)fclose(file);
    passwd = ReadImage(resp, exception);
    if (passwd == (Image *)NULL)
      break;
    (void)FormatLocaleString(passwd->filename, MaxTextExtent, "slide_%02ld.sfw",
                             (long)passwd->scene);
    if (image != (Image *)NULL) {
      for (p = image; p->next != (Image *)NULL; p = GetNextImageInList(p))
        ;
      passwd->previous = p;
      passwd->scene = p->scene + 1;
      p->next = passwd;
    } else
      image = passwd;
    if (image_info->number_scenes != 0)
      if (passwd->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    output =
        SetImageProgress(image, LoadImagesTag, TellBlob(sv), GetBlobSize(sv));
    if (output == MagickFalse)
      break;
  }
  if (-1 != unique_file)
    (void)close(unique_file);
  (void)RelinquishUniqueFileResource(resp->filename);
  resp = DestroyImageInfo(resp);
  if (MagickFalse != EOFBlob(image)) {
    char *minlen;
    minlen = GetExceptionMessage(errno);
    (void)ThrowMagickException(exception, GetMagickModule(), CorruptImageError,
                               "UnexpectedEndOfFile", "`%s': %s",
                               image->filename, minlen);
    minlen = DestroyString(minlen);
  }
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}