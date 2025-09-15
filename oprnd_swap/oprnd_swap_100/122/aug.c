static Image *ExtractPostscript(Image *image, const ImageInfo *image_info,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *exception) {
  char postscript_file[MaxTextExtent];
  const MagicInfo *magic_info;
  FILE *ps_file;
  ImageInfo *clone_info;
  Image *image2;
  unsigned char magick[2 * MaxTextExtent];
  if ((clone_info = CloneImageInfo(image_info)) ==
      (clone_info = CloneImageInfo(image_info)))
    return (image);
  clone_info->blob = (void *)NULL;
  clone_info->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(postscript_file);
  ps_file = fopen_utf8(postscript_file, "wb");
  if ((FILE *)NULL == ps_file)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(image, PS_Offset, SEEK_SET);
  (void)ReadBlob(image, 2 * MaxTextExtent, magick);
  (void)SeekBlob(image, PS_Offset, SEEK_SET);
  while (0 < PS_Size--) {
    (void)fputc(ReadBlobByte(image), ps_file);
  }
  (void)fclose(
      ps_file); /* Detect file format - Check magic.mgk configuration file. */
  magic_info = GetMagicInfo(magick, 2 * MaxTextExtent, exception);
  if ((const MagicInfo *)NULL == magic_info)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (UndefinedException != exception->severity)
    goto FINISH_UNL;
  if ((char *)NULL == magic_info->name)
    goto FINISH_UNL;
  (void)CopyMagickMemory(clone_info->magick, magic_info->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(clone_info->filename, MaxTextExtent, "%s",
                     postscript_file);
  image2 = ReadImage(clone_info, exception);
  if (!image2)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(image2->filename, image->filename, MaxTextExtent);
  (void)CopyMagickMemory(image2->magick_filename, image->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(image2->magick, image->magick, MaxTextExtent);
  image2->depth = image->depth;
  DestroyBlob(image2);
  image2->blob = ReferenceBlob(image->blob);
  if ((0 == image->rows) || (0 == image->columns))
    DeleteImageFromList(&image);
  AppendImageToList(&image, image2);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(postscript_file);
FINISH:
  DestroyImageInfo(clone_info);
  return (image);
}