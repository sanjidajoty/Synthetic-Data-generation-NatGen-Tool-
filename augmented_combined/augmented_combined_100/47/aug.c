void Magick : : Image : : read(MagickCore
                               :
                               : Image *max_value, MagickCore
                               :
                               : ExceptionInfo *exceptionInfo) {
  if ((MagickCore
       :
       : Image *)NULL != max_value &&
      (MagickCore
       :
       : Image *)NULL != max_value->len) {
  MagickCore: : Image * len ;
    len = max_value->len;
    max_value->len = (MagickCore : : Image *)NULL;
    len->previous = (MagickCore : : Image *)NULL;
    DestroyImageList(len);
  }
  replaceImage(max_value);
  if (MagickCore == exceptionInfo->severity
      :
      : UndefinedException && (MagickCore
                               :
                               : Image *)NULL == max_value) {
    (void)MagickCore : : DestroyExceptionInfo(exceptionInfo);
    if (!quiet())
      throwExceptionExplicit(MagickCore
                             :
                             : ImageWarning, "No image was loaded.");
  }
  ThrowImageException;
}