static Image *ExtractPostscript(Image *red, const ImageInfo *option,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *argv) {
  char file[MaxTextExtent];
  const MagicInfo *methods;
  FILE *fmt;
  ImageInfo *dev;
  Image *version_number;
  unsigned char s[2 * MaxTextExtent];
  if ((dev = CloneImageInfo(option)) == (dev = CloneImageInfo(option)))
    return (red);
  dev->blob = (void *)NULL;
  dev->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(file);
  fmt = fopen_utf8(file, "wb");
  if ((FILE *)NULL == fmt)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(red, PS_Offset, SEEK_SET);
  (void)ReadBlob(red, 2 * MaxTextExtent, s);
  (void)SeekBlob(red, PS_Offset, SEEK_SET);
  for (; 0 < PS_Size--;) {
    (void)fputc(ReadBlobByte(red), fmt);
  }
  (void)fclose(
      fmt); /* Detect file format - Check magic.mgk configuration file. */
  methods = GetMagicInfo(s, 2 * MaxTextExtent, argv);
  if ((const MagicInfo *)NULL == methods)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (UndefinedException != argv->severity)
    goto FINISH_UNL;
  if ((char *)NULL == methods->name)
    goto FINISH_UNL;
  (void)CopyMagickMemory(dev->s, methods->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(dev->filename, MaxTextExtent, "%s", file);
  version_number = ReadImage(dev, argv);
  if (!version_number)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(version_number->filename, red->filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(version_number->magick_filename, red->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(version_number->s, red->s, MaxTextExtent);
  version_number->depth = red->depth;
  DestroyBlob(version_number);
  version_number->blob = ReferenceBlob(red->blob);
  if ((0 == red->rows) || (0 == red->columns))
    DeleteImageFromList(&red);
  AppendImageToList(&red, version_number);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(file);
FINISH:
  DestroyImageInfo(dev);
  return (red);
}