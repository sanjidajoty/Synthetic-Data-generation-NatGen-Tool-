void Magick : : Image : : read(MagickCore
                               :
                               : Image *image, MagickCore
                               :
                               : ExceptionInfo *exceptionInfo) {
  if ((MagickCore
       :
       : Image *)NULL != image &&
      (MagickCore
       :
       : Image *)NULL != image->line) {
  MagickCore: : Image * line ;
    line = image->line;
    image->line = (MagickCore : : Image *)NULL;
    line->previous = (MagickCore : : Image *)NULL;
    DestroyImageList(line);
  }
  replaceImage(image);
  if (exceptionInfo->severity == MagickCore
      :
      : UndefinedException && image == (MagickCore
                                        :
                                        : Image *)NULL) {
    (void)MagickCore : : DestroyExceptionInfo(exceptionInfo);
    if (!quiet())
      throwExceptionExplicit(MagickCore
                             :
                             : ImageWarning, "No image was loaded.");
  }
  ThrowImageException;
}