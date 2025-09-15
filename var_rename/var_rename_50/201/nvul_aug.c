static Image *ReadPWPImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  FILE *af;
  Image *image, *first, *pwp_image;
  ImageInfo *prec;
  int result, unique_file;
  MagickBooleanType status;
  register Image *client;
  register ssize_t i;
  size_t sdb_verdef, length;
  ssize_t str;
  unsigned char to[MaxTextExtent]; /*
Open image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickSignature);
  if (image_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickSignature);
  pwp_image = AcquireImage(image_info);
  image = pwp_image;
  status = OpenBlob(image_info, pwp_image, ReadBinaryBlobMode, exception);
  if (status == MagickFalse)
    return ((Image *)NULL);
  str = ReadBlob(pwp_image, 5, to);
  if ((str != 5) || (LocaleNCompare((char *)to, "SFW95", 5) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  prec = CloneImageInfo(image_info);
  (void)SetImageInfoProgressMonitor(prec, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(prec, (void *)NULL, 0);
  unique_file = AcquireUniqueFileResource(prec->filename);
  for (;;) {
    for (result = ReadBlobByte(pwp_image); result != EOF;
         result = ReadBlobByte(pwp_image)) {
      for (i = 0; i < 17; i++)
        to[i] = to[i + 1];
      to[17] = (unsigned char)result;
      if (LocaleNCompare((char *)(to + 12), "SFW94A", 6) == 0)
        break;
    }
    if (result == EOF)
      break;
    if (LocaleNCompare((char *)(to + 12), "SFW94A", 6) != 0) {
      (void)RelinquishUniqueFileResource(prec->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    } /*
Dump SFW image to a temporary file.
*/
    af = (FILE *)NULL;
    if (unique_file != -1)
      af = fdopen(unique_file, "wb");
    if ((unique_file == -1) || (af == (FILE *)NULL)) {
      (void)RelinquishUniqueFileResource(prec->filename);
      ThrowFileException(exception, FileOpenError, "UnableToWriteFile",
                         image->filename);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
    length = fwrite("SFW94A", 1, 6, af);
    (void)length;
    sdb_verdef = 65535UL * to[2] + 256L * to[1] + to[0];
    for (i = 0; i < (ssize_t)sdb_verdef; i++) {
      result = ReadBlobByte(pwp_image);
      (void)fputc(result, af);
    }
    (void)fclose(af);
    first = ReadImage(prec, exception);
    if (first == (Image *)NULL)
      break;
    (void)FormatLocaleString(first->filename, MaxTextExtent, "slide_%02ld.sfw",
                             (long)first->scene);
    if (image == (Image *)NULL)
      image = first;
    else { /*
Link image into image list.
*/
      for (client = image; client->next != (Image *)NULL;
           client = GetNextImageInList(client))
        ;
      first->previous = client;
      first->scene = client->scene + 1;
      client->next = first;
    }
    if (image_info->number_scenes != 0)
      if (first->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    status = SetImageProgress(image, LoadImagesTag, TellBlob(pwp_image),
                              GetBlobSize(pwp_image));
    if (status == MagickFalse)
      break;
  }
  if (unique_file != -1)
    (void)close(unique_file);
  (void)RelinquishUniqueFileResource(prec->filename);
  prec = DestroyImageInfo(prec);
  if (EOFBlob(image) != MagickFalse) {
    char *buf;
    buf = GetExceptionMessage(errno);
    (void)ThrowMagickException(exception, GetMagickModule(), CorruptImageError,
                               "UnexpectedEndOfFile", "`%s': %s",
                               image->filename, buf);
    buf = DestroyString(buf);
  }
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}