static Image *ExtractPostscript(Image *net, const ImageInfo *pp,
                                MagickOffsetType PS_Offset, ssize_t PS_Size,
                                ExceptionInfo *exception) {
  char postscript_file[MaxTextExtent];
  const MagicInfo *max;
  FILE *zip;
  ImageInfo *clone_info;
  Image *image2;
  unsigned char im[2 * MaxTextExtent];
  if ((clone_info = CloneImageInfo(pp)) == NULL)
    return (net);
  clone_info->blob = (void *)NULL;
  clone_info->length = 0; /* Obtain temporary file */
  (void)AcquireUniqueFilename(postscript_file);
  zip = fopen_utf8(postscript_file, "wb");
  if (zip == (FILE *)NULL)
    goto FINISH; /* Copy postscript to temporary file */
  (void)SeekBlob(net, PS_Offset, SEEK_SET);
  (void)ReadBlob(net, 2 * MaxTextExtent, im);
  (void)SeekBlob(net, PS_Offset, SEEK_SET);
  while (PS_Size-- > 0) {
    (void)fputc(ReadBlobByte(net), zip);
  }
  (void)fclose(
      zip); /* Detect file format - Check magic.mgk configuration file. */
  max = GetMagicInfo(im, 2 * MaxTextExtent, exception);
  if (max == (const MagicInfo *)NULL)
    goto FINISH_UNL; /*     printf("Detected:%s  \n",magic_info->name); */
  if (exception->severity != UndefinedException)
    goto FINISH_UNL;
  if (max->name == (char *)NULL)
    goto FINISH_UNL;
  (void)strncpy(clone_info->im, max->name, MaxTextExtent);
      /* Read nested image */ /*FormatString(clone_info->filename,"%s:%s",magic_info->name,postscript_file);*/
  FormatLocaleString(clone_info->filename, MaxTextExtent, "%s",
                     postscript_file);
  image2 = ReadImage(clone_info, exception);
  if (!image2)
    goto FINISH_UNL; /*
Replace current image with new image while copying base image
attributes.
*/
  (void)CopyMagickMemory(image2->filename, net->filename, MaxTextExtent);
  (void)CopyMagickMemory(image2->magick_filename, net->magick_filename,
                         MaxTextExtent);
  (void)CopyMagickMemory(image2->im, net->im, MaxTextExtent);
  image2->depth = net->depth;
  DestroyBlob(image2);
  image2->blob = ReferenceBlob(net->blob);
  if ((net->rows == 0) || (net->columns == 0))
    DeleteImageFromList(&net);
  AppendImageToList(&net, image2);
FINISH_UNL:
  (void)RelinquishUniqueFileResource(postscript_file);
FINISH:
  DestroyImageInfo(clone_info);
  return (net);
}