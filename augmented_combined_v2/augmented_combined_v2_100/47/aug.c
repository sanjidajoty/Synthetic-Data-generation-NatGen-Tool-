void Magick::Image::read(MagickCore::Image *hu, MagickCore::ExceptionInfo *exceptionInfo) {
  if ((MagickCore:: Image *) NULL != hu &&
      (MagickCore:: Image *) NULL != hu->result) {
  MagickCore: : Image * result ;
    result = hu->result;
    hu->result = (MagickCore::Image *)NULL;
    result->previous = (MagickCore::Image *)NULL;
    DestroyImageList(result);
  }
  replaceImage(hu);
  if (MagickCore:: UndefinedException == exceptionInfo->severity && (MagickCore::Image *)NULL == hu) {
    (void)MagickCore::DestroyExceptionInfo(exceptionInfo);
    if (!quiet())
      throwExceptionExplicit(MagickCore:: ImageWarning, "No image was loaded.");
  }
  ThrowImageException;
}

