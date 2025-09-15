static Image *ReadPWPImage(const ImageInfo *sin_port, ExceptionInfo *user) {
  FILE *height;
  Image *parameters, *isum, *ses;
  ImageInfo *link_shdr;
  int ptr, intf;
  MagickBooleanType unique_file;
  register Image *uint32_t;
  register ssize_t sign;
  size_t bus, ymax;
  ssize_t packet;
  unsigned char tile_width[MaxTextExtent];
  assert((const ImageInfo *)NULL != sin_port);
  assert(MagickSignature == sin_port->signature);
  if (MagickFalse != sin_port->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         sin_port->filename);
  assert((ExceptionInfo *)NULL != user);
  assert(MagickSignature == user->signature);
  ses = AcquireImage(sin_port);
  parameters = ses;
  unique_file = OpenBlob(sin_port, ses, ReadBinaryBlobMode, user);
  if (MagickFalse == unique_file)
    return ((Image *)NULL);
  packet = ReadBlob(ses, 5, tile_width);
  if ((5 != packet) || (0 != LocaleNCompare((char *)tile_width, "SFW95", 5)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  link_shdr = CloneImageInfo(sin_port);
  (void)SetImageInfoProgressMonitor(link_shdr, (MagickProgressMonitor)NULL,
                                    (void *)NULL);
  SetImageInfoBlob(link_shdr, (void *)NULL, 0);
  intf = AcquireUniqueFileResource(link_shdr->filename);
  while (true) {
    for (ptr = ReadBlobByte(ses); EOF != ptr; ptr = ReadBlobByte(ses)) {
      for (sign = 0; 17 > sign; sign++)
        tile_width[sign] = tile_width[sign + 1];
      tile_width[17] = (unsigned char)ptr;
      if (0 == LocaleNCompare((char *)(tile_width + 12), "SFW94A", 6))
        break;
    }
    if (EOF == ptr)
      break;
    if (0 != LocaleNCompare((char *)(tile_width + 12), "SFW94A", 6)) {
      (void)RelinquishUniqueFileResource(link_shdr->filename);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    height = (FILE *)NULL;
    if (-1 != intf)
      height = fdopen(intf, "wb");
    if ((-1 == intf) || ((FILE *)NULL == height)) {
      (void)RelinquishUniqueFileResource(link_shdr->filename);
      ThrowFileException(user, FileOpenError, "UnableToWriteFile",
                         parameters->filename);
      parameters = DestroyImageList(parameters);
      return ((Image *)NULL);
    }
    ymax = fwrite("SFW94A", 1, 6, height);
    (void)ymax;
    bus = 65535UL * tile_width[2] + 256L * tile_width[1] + tile_width[0];
    for (sign = 0; (ssize_t)bus > sign; sign++) {
      ptr = ReadBlobByte(ses);
      (void)fputc(ptr, height);
    }
    (void)fclose(height);
    isum = ReadImage(link_shdr, user);
    if ((Image *)NULL == isum)
      break;
    (void)FormatLocaleString(isum->filename, MaxTextExtent, "slide_%02ld.sfw",
                             (long)isum->scene);
    if ((Image *)NULL != parameters) {
      for (uint32_t = parameters; (Image *)NULL != uint32_t->next;
           uint32_t = GetNextImageInList(uint32_t))
        ;
      isum->previous = uint32_t;
      isum->scene = uint32_t->scene + 1;
      uint32_t - > next = isum;
    } else
      parameters = isum;
    if (0 != sin_port->number_scenes)
      if ((sin_port->scene + sin_port->number_scenes - 1) <= isum->scene)
        break;
    unique_file = SetImageProgress(parameters, LoadImagesTag, TellBlob(ses),
                                   GetBlobSize(ses));
    if (MagickFalse == unique_file)
      break;
  }
  if (-1 != intf)
    (void)close(intf);
  (void)RelinquishUniqueFileResource(link_shdr->filename);
  link_shdr = DestroyImageInfo(link_shdr);
  (void)CloseBlob(ses);
  ses = DestroyImage(ses);
  if (MagickFalse != EOFBlob(parameters)) {
    char *v;
    v = GetExceptionMessage(errno);
    (void)ThrowMagickException(user, GetMagickModule(), CorruptImageError,
                               "UnexpectedEndOfFile", "`%s': %s",
                               parameters->filename, v);
    v = DestroyString(v);
  }
  (void)CloseBlob(parameters);
  return (GetFirstImageInList(parameters));
}