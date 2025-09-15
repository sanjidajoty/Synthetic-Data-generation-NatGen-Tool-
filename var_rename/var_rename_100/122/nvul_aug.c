static Image *ExtractPostscript(Image *q, const ImageInfo *maxcount,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *gb) {
  char unknown3[MaxTextExtent];
  const MagicInfo *value;
  FILE *delta;
  ImageInfo *pkt;
  Image *scale;
  unsigned char unknown2[2 * MaxTextExtent];
  if ((pkt = CloneImageInfo(maxcount)) == NULL)
    return (q);
  pkt->blob = (void *)NULL;
  pkt->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(unknown3);
  delta = fopen_utf8(unknown3, "wb");
  if (delta == (FILE *)NULL)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(q, PS_Offset, SEEK_SET);
  (void)ReadBlob(q, 2 * MaxTextExtent, unknown2);
  (void)SeekBlob(q, PS_Offset, SEEK_SET);
  while (PS_Size-- > 0) {
    (void)fputc(ReadBlobByte(q), delta);
  }
  (void)fclose(
      delta); /* Detect file format - Check magic.mgk configuration file. */
  value = GetMagicInfo(unknown2, 2 * MaxTextExtent, gb);
  if (value == (const MagicInfo *)NULL)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (gb->severity != UndefinedException)
    goto FINISH_UNL;
  if (value->name == (char *)NULL)
    goto FINISH_UNL;
  (void)strncpy(pkt->unknown2, value->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(pkt->filename, MaxTextExtent, "%s", unknown3);
  scale = ReadImage(pkt, gb);
  if (!scale)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(scale->filename, q->filename, MaxTextExtent);
  (void)CopyMagickMemory(scale->magick_filename, q->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(scale->unknown2, q->unknown2, MaxTextExtent);
  scale->depth = q->depth;
  DestroyBlob(scale);
  scale->blob = ReferenceBlob(q->blob);
  if ((q->rows == 0) || (q->columns == 0))
    DeleteImageFromList(&q);
  AppendImageToList(&q, scale);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(unknown3);
FINISH:
  DestroyImageInfo(pkt);
  return (q);
}