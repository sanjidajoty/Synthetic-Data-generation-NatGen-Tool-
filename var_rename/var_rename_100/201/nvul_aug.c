static Image *ReadPWPImage(const ImageInfo *sv, ExceptionInfo *count) {
  FILE *substream;
  Image *errno, *out_size, *version_number;
  ImageInfo *opacity;
  int mask, out;
  MagickBooleanType to;
  register Image *rotated_image;
  register ssize_t mr;
  size_t images, c;
  ssize_t s_len;
  unsigned char self[MaxTextExtent]; /*
Open image file.
*/
  assert(sv != (const ImageInfo *)NULL);
  assert(sv->signature == MagickSignature);
  if (sv->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", sv->filename);
  assert(count != (ExceptionInfo *)NULL);
  assert(count->signature == MagickSignature);
  version_number = AcquireImage(sv);
  errno = version_number;
  to = OpenBlob(sv, version_number, ReadBinaryBlobMode, count);
  if (to == MagickFalse)
    return ((Image *)NULL);
  s_len = ReadBlob(version_number, 5, self);
  if ((s_len != 5) || (LocaleNCompare((char *)self, "SFW95", 5) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  opacity = CloneImageInfo(sv);
  (void)SetImageInfoProgressMonitor(opacity, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(opacity, (void *)NULL, 0);
  out = AcquireUniqueFileResource(opacity->filename);
  for (;;) {
    for (mask = ReadBlobByte(version_number); mask != EOF;
         mask = ReadBlobByte(version_number)) {
      for (mr = 0; mr < 17; mr++)
        self[mr] = self[mr + 1];
      self[17] = (unsigned char)mask;
      if (LocaleNCompare((char *)(self + 12), "SFW94A", 6) == 0)
        break;
    }
    if (mask == EOF)
      break;
    if (LocaleNCompare((char *)(self + 12), "SFW94A", 6) != 0) {
      (void)RelinquishUniqueFileResource(opacity->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    } /*
Dump SFW image to a temporary file.
*/
    substream = (FILE *)NULL;
    if (out != -1)
      substream = fdopen(out, "wb");
    if ((out == -1) || (substream == (FILE *)NULL)) {
      (void)RelinquishUniqueFileResource(opacity->filename);
      ThrowFileException(count, FileOpenError, "UnableToWriteFile",
                         errno->filename);
      errno = DestroyImageList(errno);
      return ((Image *)NULL);
    }
    c = fwrite("SFW94A", 1, 6, substream);
    (void)c;
    images = 65535UL * self[2] + 256L * self[1] + self[0];
    for (mr = 0; mr < (ssize_t)images; mr++) {
      mask = ReadBlobByte(version_number);
      (void)fputc(mask, substream);
    }
    (void)fclose(substream);
    out_size = ReadImage(opacity, count);
    if (out_size == (Image *)NULL)
      break;
    (void)FormatLocaleString(out_size->filename, MaxTextExtent,
                             "slide_%02ld.sfw", (long)out_size->scene);
    if (errno == (Image *)NULL)
      errno = out_size;
    else { /*
Link image into image list.
*/
      for (rotated_image = errno; rotated_image->next != (Image *)NULL;
           rotated_image = GetNextImageInList(rotated_image))
        ;
      out_size->previous = rotated_image;
      out_size->scene = rotated_image->scene + 1;
      rotated_image->next = out_size;
    }
    if (sv->number_scenes != 0)
      if (out_size->scene >= (sv->scene + sv->number_scenes - 1))
        break;
    to = SetImageProgress(errno, LoadImagesTag, TellBlob(version_number),
                          GetBlobSize(version_number));
    if (to == MagickFalse)
      break;
  }
  if (out != -1)
    (void)close(out);
  (void)RelinquishUniqueFileResource(opacity->filename);
  opacity = DestroyImageInfo(opacity);
  if (EOFBlob(errno) != MagickFalse) {
    char *tag;
    tag = GetExceptionMessage(errno);
    (void)ThrowMagickException(count, GetMagickModule(), CorruptImageError,
                               "UnexpectedEndOfFile", "`%s': %s",
                               errno->filename, tag);
    tag = DestroyString(tag);
  }
  (void)CloseBlob(errno);
  return (GetFirstImageInList(errno));
}