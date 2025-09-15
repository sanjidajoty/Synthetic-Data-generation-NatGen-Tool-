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
       : Image *)NULL != image->byte) {
  MagickCore: : Image * byte ;
    byte = image->byte;
    image->byte = (MagickCore : : Image *)NULL;
    byte->previous = (MagickCore : : Image *)NULL;
    DestroyImageList(byte);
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
    return;
  }
  ThrowImageException;
}