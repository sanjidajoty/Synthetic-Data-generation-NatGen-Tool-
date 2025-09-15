static Image *ReadPWPImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  FILE *file;
  Image *image, *next_image, *pwp_image;
  ImageInfo *read_info;
  int c, unique_file;
  MagickBooleanType status;
  register Image *p;
  register ssize_t i;
  size_t filesize, length;
  ssize_t count;
  unsigned char magick[MaxTextExtent]; /*
Open image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  pwp_image = AcquireImage(image_info);
  image = pwp_image;
  status = OpenBlob(image_info, pwp_image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status)
    return ((Image *)NULL);
  count = ReadBlob(pwp_image, 5, magick);
  if ((5 != count) || (0 != LocaleNCompare((char *)magick, "SFW95", 5)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  read_info = CloneImageInfo(image_info);
  (void)SetImageInfoProgressMonitor(read_info, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(read_info, (void *)NULL, 0);
  unique_file = AcquireUniqueFileResource(read_info->filename);
  for (;;) {
    for (c = ReadBlobByte(pwp_image); EOF != c; c = ReadBlobByte(pwp_image)) {
      for (i = 0; 17 > i; i++)
        magick[i] = magick[i + 1];
      magick[17] = (unsigned char)c;
      if (0 == LocaleNCompare((char *)(magick + 12), "SFW94A", 6))
        break;
    }
    if (EOF == c)
      break;
    if (0 != LocaleNCompare((char *)(magick + 12), "SFW94A", 6)) {
      (void)RelinquishUniqueFileResource(read_info->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    } /*
Dump SFW image to a temporary file.
*/
    file = (FILE *)NULL;
    if (-1 != unique_file)
      file = fdopen(unique_file, "wb");
    if ((-1 == unique_file) || ((FILE *)NULL == file)) {
      (void)RelinquishUniqueFileResource(read_info->filename);
      ThrowFileException(exception, FileOpenError, "UnableToWriteFile",
                         image->filename);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
    length = fwrite("SFW94A", 1, 6, file);
    (void)length;
    filesize = 65535UL * magick[2] + 256L * magick[1] + magick[0];
    for (i = 0; (ssize_t)filesize > i; i++) {
      c = ReadBlobByte(pwp_image);
      (void)fputc(c, file);
    }
    (void)fclose(file);
    next_image = ReadImage(read_info, exception);
    if ((Image *)NULL == next_image)
      break;
    (void)FormatLocaleString(next_image->filename, MaxTextExtent,
                             "slide_%02ld.sfw", (long)next_image->scene);
    if ((Image *)NULL == image)
      image = next_image;
    else { /*
Link image into image list.
*/
      for (p = image; (Image *)NULL != p->next; p = GetNextImageInList(p))
        ;
      next_image->previous = p;
      next_image->scene = p->scene + 1;
      p->next = next_image;
    }
    if (0 != image_info->number_scenes)
      if ((image_info->scene + image_info->number_scenes - 1) <=
          next_image->scene)
        break;
    status = SetImageProgress(image, LoadImagesTag, TellBlob(pwp_image),
                              GetBlobSize(pwp_image));
    if (MagickFalse == status)
      break;
  }
  if (-1 != unique_file)
    (void)close(unique_file);
  (void)RelinquishUniqueFileResource(read_info->filename);
  read_info = DestroyImageInfo(read_info);
  (void)CloseBlob(pwp_image);
  pwp_image = DestroyImage(pwp_image);
  if (MagickFalse != EOFBlob(image)) {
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