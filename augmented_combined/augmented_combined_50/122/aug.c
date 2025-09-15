static Image *ExtractPostscript(Image *pid, const ImageInfo *image_info,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *tmp) {
  char postscript_file[MaxTextExtent];
  const MagicInfo *magic_info;
  FILE *proto;
  ImageInfo *o;
  Image *image2;
  unsigned char uc[2 * MaxTextExtent];
  if ((o = CloneImageInfo(image_info)) == (o = CloneImageInfo(image_info)))
    return (pid);
  o->blob = (void *)NULL;
  o->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(postscript_file);
  proto = fopen_utf8(postscript_file, "wb");
  if ((FILE *)NULL == proto)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(pid, PS_Offset, SEEK_SET);
  (void)ReadBlob(pid, 2 * MaxTextExtent, uc);
  (void)SeekBlob(pid, PS_Offset, SEEK_SET);
  for (; 0 < PS_Size--;) {
    (void)fputc(ReadBlobByte(pid), proto);
  }
  (void)fclose(
      proto); /* Detect file format - Check magic.mgk configuration file. */
  magic_info = GetMagicInfo(uc, 2 * MaxTextExtent, tmp);
  if ((const MagicInfo *)NULL == magic_info)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (tmp->severity != UndefinedException)
    goto FINISH_UNL;
  if (magic_info->name == (char *)NULL)
    goto FINISH_UNL;
  (void)CopyMagickMemory(o->uc, magic_info->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(o->filename, MaxTextExtent, "%s", postscript_file);
  image2 = ReadImage(o, tmp);
  if (!image2)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(image2->filename, pid->filename, MaxTextExtent);
  (void)CopyMagickMemory(image2->magick_filename, pid->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(image2->uc, pid->uc, MaxTextExtent);
  image2->depth = pid->depth;
  DestroyBlob(image2);
  image2->blob = ReferenceBlob(pid->blob);
  if ((pid->rows == 0) || (pid->columns == 0))
    DeleteImageFromList(&pid);
  AppendImageToList(&pid, image2);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(postscript_file);
FINISH:
  DestroyImageInfo(o);
  return (pid);
}