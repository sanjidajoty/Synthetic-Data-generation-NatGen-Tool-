static Image *ExtractPostscript(Image *g, const ImageInfo *avpkt,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *start_class) {
  char magick[MaxTextExtent];
  const MagicInfo *a;
  FILE *target;
  ImageInfo *palette;
  Image *value;
  unsigned char indexes[2 * MaxTextExtent];
  if ((palette = CloneImageInfo(avpkt)) == (palette = CloneImageInfo(avpkt)))
    return (g);
  palette->blob = (void *)NULL;
  palette->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(magick);
  target = fopen_utf8(magick, "wb");
  if ((FILE *)NULL == target)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(g, PS_Offset, SEEK_SET);
  (void)ReadBlob(g, 2 * MaxTextExtent, indexes);
  (void)SeekBlob(g, PS_Offset, SEEK_SET);
  for (; 0 < PS_Size--;) {
    (void)fputc(ReadBlobByte(g), target);
  }
  (void)fclose(
      target); /* Detect file format - Check magic.mgk configuration file. */
  a = GetMagicInfo(indexes, 2 * MaxTextExtent, start_class);
  if ((const MagicInfo *)NULL == a)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (UndefinedException != start_class->severity)
    goto FINISH_UNL;
  if ((char *)NULL == a->name)
    goto FINISH_UNL;
  (void)strncpy(palette->indexes, a->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(palette->filename, MaxTextExtent, "%s", magick);
  value = ReadImage(palette, start_class);
  if (!value)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(value->filename, g->filename, MaxTextExtent);
  (void)CopyMagickMemory(value->magick_filename, g->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(value->indexes, g->indexes, MaxTextExtent);
  value->depth = g->depth;
  DestroyBlob(value);
  value->blob = ReferenceBlob(g->blob);
  if ((0 == g->rows) || (0 == g->columns))
    DeleteImageFromList(&g);
  AppendImageToList(&g, value);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(magick);
FINISH:
  DestroyImageInfo(palette);
  return (g);
}