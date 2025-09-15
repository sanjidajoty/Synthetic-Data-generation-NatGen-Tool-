void Magick : : Image : : read(MagickCore
                               :
                               : Image *s, MagickCore
                               :
                               : ExceptionInfo *exceptionInfo) {
  if ((MagickCore
       :
       : Image *)NULL != s &&
      (MagickCore
       :
       : Image *)NULL != s->next) {
  MagickCore: : Image * next ;
    next = s->next;
    s->next = (MagickCore : : Image *)NULL;
    next->previous = (MagickCore : : Image *)NULL;
    DestroyImageList(next);
  }
  replaceImage(s);
  if (MagickCore == exceptionInfo->severity
      :
      : UndefinedException && (MagickCore
                               :
                               : Image *)NULL == s) {
    (void)MagickCore : : DestroyExceptionInfo(exceptionInfo);
    if (!quiet())
      throwExceptionExplicit(MagickCore
                             :
                             : ImageWarning, "No image was loaded.");
    return;
  }
  ThrowImageException;
}