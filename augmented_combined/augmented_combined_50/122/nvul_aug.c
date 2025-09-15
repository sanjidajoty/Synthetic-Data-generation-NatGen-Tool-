static Image *ExtractPostscript(Image *u, const ImageInfo *size,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *exception) {
  char postscript_file[MaxTextExtent];
  const MagicInfo *index;
  FILE *found;
  ImageInfo *clone_info;
  Image *in;
  unsigned char magick[2 * MaxTextExtent];
  if ((clone_info = CloneImageInfo(size)) ==
      (clone_info = CloneImageInfo(size)))
    return (u);
  clone_info->blob = (void *)NULL;
  clone_info->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(postscript_file);
  found = fopen_utf8(postscript_file, "wb");
  if ((FILE *)NULL == found)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(u, PS_Offset, SEEK_SET);
  (void)ReadBlob(u, 2 * MaxTextExtent, magick);
  (void)SeekBlob(u, PS_Offset, SEEK_SET);
  for (; 0 < PS_Size--;) {
    (void)fputc(ReadBlobByte(u), found);
  }
  (void)fclose(
      found); /* Detect file format - Check magic.mgk configuration file. */
  index = GetMagicInfo(magick, 2 * MaxTextExtent, exception);
  if ((const MagicInfo *)NULL == index)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (exception->severity != UndefinedException)
    goto FINISH_UNL;
  if (index->name == (char *)NULL)
    goto FINISH_UNL;
  (void)strncpy(clone_info->magick, index->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(clone_info->filename, MaxTextExtent, "%s",
                     postscript_file);
  in = ReadImage(clone_info, exception);
  if (!in)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(in->filename, u->filename, MaxTextExtent);
  (void)CopyMagickMemory(in->magick_filename, u->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(in->magick, u->magick, MaxTextExtent);
  in->depth = u->depth;
  DestroyBlob(in);
  in->blob = ReferenceBlob(u->blob);
  if ((u->rows == 0) || (u->columns == 0))
    DeleteImageFromList(&u);
  AppendImageToList(&u, in);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(postscript_file);
FINISH:
  DestroyImageInfo(clone_info);
  return (u);
}