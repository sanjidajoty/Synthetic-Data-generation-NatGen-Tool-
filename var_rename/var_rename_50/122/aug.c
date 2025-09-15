static Image *ExtractPostscript(Image *image, const ImageInfo *image_info,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *fs) {
  char postscript_file[MaxTextExtent];
  const MagicInfo *duration;
  FILE *node;
  ImageInfo *property;
  Image *image2;
  unsigned char compno[2 * MaxTextExtent];
  if ((property = CloneImageInfo(image_info)) == NULL)
    return (image);
  property->blob = (void *)NULL;
  property->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(postscript_file);
  node = fopen_utf8(postscript_file, "wb");
  if (node == (FILE *)NULL)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(image, PS_Offset, SEEK_SET);
  (void)ReadBlob(image, 2 * MaxTextExtent, compno);
  (void)SeekBlob(image, PS_Offset, SEEK_SET);
  while (PS_Size-- > 0) {
    (void)fputc(ReadBlobByte(image), node);
  }
  (void)fclose(
      node); /* Detect file format - Check magic.mgk configuration file. */
  duration = GetMagicInfo(compno, 2 * MaxTextExtent, fs);
  if (duration == (const MagicInfo *)NULL)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (fs->severity != UndefinedException)
    goto FINISH_UNL;
  if (duration->name == (char *)NULL)
    goto FINISH_UNL;
  (void)CopyMagickMemory(property->compno, duration->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(property->filename, MaxTextExtent, "%s", postscript_file);
  image2 = ReadImage(property, fs);
  if (!image2)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(image2->filename, image->filename, MaxTextExtent);
  (void)CopyMagickMemory(image2->magick_filename, image->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(image2->compno, image->compno, MaxTextExtent);
  image2->depth = image->depth;
  DestroyBlob(image2);
  image2->blob = ReferenceBlob(image->blob);
  if ((image->rows == 0) || (image->columns == 0))
    DeleteImageFromList(&image);
  AppendImageToList(&image, image2);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(postscript_file);
FINISH:
  DestroyImageInfo(property);
  return (image);
}