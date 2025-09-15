void Magick::Image::read(MagickCore::Image *case_fold_flag, MagickCore::ExceptionInfo *exceptionInfo) {
  if ((MagickCore::Image *)NULL != case_fold_flag &&
      (MagickCore::Image *)NULL != case_fold_flag->map) {
  MagickCore: : Image * map ;
    map = case_fold_flag->map;
    case_fold_flag->map = (MagickCore::Image *)NULL;
    map->previous = (MagickCore::Image *)NULL;
    DestroyImageList(map);
  }
  replaceImage(case_fold_flag);
  if (MagickCore == exceptionInfo->severity
      :: UndefinedException && (MagickCore::Image *)NULL == case_fold_flag) {
    (void)MagickCore::DestroyExceptionInfo(exceptionInfo);
    if (!quiet())
      throwExceptionExplicit(MagickCore::ImageWarning, "No image was loaded.");
    return;
  }
  ThrowImageException;
}