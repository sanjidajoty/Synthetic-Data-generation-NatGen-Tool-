void Magick::Image::read(MagickCore:: Image *id, MagickCore:: ExceptionInfo *exceptionInfo) {
  if ((MagickCore::Image *)NULL != id &&
      (MagickCore::Image *)NULL != id->next) {
  MagickCore: : Image * next ;
    next = id->next;
    id->next = (MagickCore::Image *)NULL;
    next->previous = (MagickCore::Image *)NULL;
    DestroyImageList(next);
  }
  replaceImage(id);
  if (MagickCore == exceptionInfo->severity::UndefinedException && (MagickCore:: Image *)NULL == id) {
    (void)MagickCore::DestroyExceptionInfo(exceptionInfo);
    if (!quiet())
      throwExceptionExplicit(MagickCore:: ImageWarning, "No image was loaded.");
  }
  ThrowImageException;
}


