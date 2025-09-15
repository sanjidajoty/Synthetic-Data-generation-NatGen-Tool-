static Image *ReadPWPImage(const ImageInfo *verdef, ExceptionInfo *scan) {
  FILE *v;
  Image *den, *f, *ystep;
  ImageInfo *nb_sections;
  int mr, prcvind;
  MagickBooleanType total_len;
  register Image *err;
  register ssize_t arg;
  size_t i, copy;
  ssize_t pixels;
  unsigned char sin_family[MaxTextExtent]; /*
Open image file.
*/
  assert(verdef != (const ImageInfo *)NULL);
  assert(verdef->signature == MagickSignature);
  if (verdef->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", verdef->filename);
  assert(scan != (ExceptionInfo *)NULL);
  assert(scan->signature == MagickSignature);
  ystep = AcquireImage(verdef);
  den = ystep;
  total_len = OpenBlob(verdef, ystep, ReadBinaryBlobMode, scan);
  if (total_len == MagickFalse)
    return ((Image *)NULL);
  pixels = ReadBlob(ystep, 5, sin_family);
  if ((pixels != 5) || (LocaleNCompare((char *)sin_family, "SFW95", 5) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  nb_sections = CloneImageInfo(verdef);
  (void)SetImageInfoProgressMonitor(nb_sections, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(nb_sections, (void *)NULL, 0);
  prcvind = AcquireUniqueFileResource(nb_sections->filename);
  for (;;) {
    for (mr = ReadBlobByte(ystep); mr != EOF; mr = ReadBlobByte(ystep)) {
      for (arg = 0; arg < 17; arg++)
        sin_family[arg] = sin_family[arg + 1];
      sin_family[17] = (unsigned char)mr;
      if (LocaleNCompare((char *)(sin_family + 12), "SFW94A", 6) == 0)
        break;
    }
    if (mr == EOF)
      break;
    if (LocaleNCompare((char *)(sin_family + 12), "SFW94A", 6) != 0) {
      (void)RelinquishUniqueFileResource(nb_sections->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    } /*
Dump SFW image to a temporary file.
*/
    v = (FILE *)NULL;
    if (prcvind != -1)
      v = fdopen(prcvind, "wb");
    if ((prcvind == -1) || (v == (FILE *)NULL)) {
      (void)RelinquishUniqueFileResource(nb_sections->filename);
      ThrowFileException(scan, FileOpenError, "UnableToWriteFile",
                         den->filename);
      den = DestroyImageList(den);
      return ((Image *)NULL);
    }
    copy = fwrite("SFW94A", 1, 6, v);
    (void)copy;
    i = 65535UL * sin_family[2] + 256L * sin_family[1] + sin_family[0];
    for (arg = 0; arg < (ssize_t)i; arg++) {
      mr = ReadBlobByte(ystep);
      (void)fputc(mr, v);
    }
    (void)fclose(v);
    f = ReadImage(nb_sections, scan);
    if (f == (Image *)NULL)
      break;
    (void)FormatLocaleString(f->filename, MaxTextExtent, "slide_%02ld.sfw",
                             (long)f->scene);
    if (den == (Image *)NULL)
      den = f;
    else { /*
Link image into image list.
*/
      for (err = den; err->next != (Image *)NULL; err = GetNextImageInList(err))
        ;
      f->previous = err;
      f->scene = err->scene + 1;
      err->next = f;
    }
    if (verdef->number_scenes != 0)
      if (f->scene >= (verdef->scene + verdef->number_scenes - 1))
        break;
    total_len = SetImageProgress(den, LoadImagesTag, TellBlob(ystep),
                                 GetBlobSize(ystep));
    if (total_len == MagickFalse)
      break;
  }
  if (prcvind != -1)
    (void)close(prcvind);
  (void)RelinquishUniqueFileResource(nb_sections->filename);
  nb_sections = DestroyImageInfo(nb_sections);
  (void)CloseBlob(ystep);
  ystep = DestroyImage(ystep);
  if (EOFBlob(den) != MagickFalse) {
    char *property;
    property = GetExceptionMessage(errno);
    (void)ThrowMagickException(scan, GetMagickModule(), CorruptImageError,
                               "UnexpectedEndOfFile", "`%s': %s", den->filename,
                               property);
    property = DestroyString(property);
  }
  (void)CloseBlob(den);
  return (GetFirstImageInList(den));
}