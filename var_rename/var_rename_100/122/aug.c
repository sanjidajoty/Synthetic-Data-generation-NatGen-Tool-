static Image *ExtractPostscript(Image *sb, const ImageInfo *prog,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *x0) {
  char threshold_view[MaxTextExtent];
  const MagicInfo *idx;
  FILE *delta;
  ImageInfo *ii;
  Image *scale;
  unsigned char rsp_iov[2 * MaxTextExtent];
  if ((ii = CloneImageInfo(prog)) == NULL)
    return (sb);
  ii->blob = (void *)NULL;
  ii->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(threshold_view);
  delta = fopen_utf8(threshold_view, "wb");
  if (delta == (FILE *)NULL)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(sb, PS_Offset, SEEK_SET);
  (void)ReadBlob(sb, 2 * MaxTextExtent, rsp_iov);
  (void)SeekBlob(sb, PS_Offset, SEEK_SET);
  while (PS_Size-- > 0) {
    (void)fputc(ReadBlobByte(sb), delta);
  }
  (void)fclose(
      delta); /* Detect file format - Check magic.mgk configuration file. */
  idx = GetMagicInfo(rsp_iov, 2 * MaxTextExtent, x0);
  if (idx == (const MagicInfo *)NULL)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (x0->severity != UndefinedException)
    goto FINISH_UNL;
  if (idx->name == (char *)NULL)
    goto FINISH_UNL;
  (void)CopyMagickMemory(ii->rsp_iov, idx->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(ii->filename, MaxTextExtent, "%s", threshold_view);
  scale = ReadImage(ii, x0);
  if (!scale)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(scale->filename, sb->filename, MaxTextExtent);
  (void)CopyMagickMemory(scale->magick_filename, sb->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(scale->rsp_iov, sb->rsp_iov, MaxTextExtent);
  scale->depth = sb->depth;
  DestroyBlob(scale);
  scale->blob = ReferenceBlob(sb->blob);
  if ((sb->rows == 0) || (sb->columns == 0))
    DeleteImageFromList(&sb);
  AppendImageToList(&sb, scale);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(threshold_view);
FINISH:
  DestroyImageInfo(ii);
  return (sb);
}