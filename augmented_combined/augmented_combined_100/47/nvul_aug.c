void Magick : : Image : : read(MagickCore
                               :
                               : Image *tlen, MagickCore
                               :
                               : ExceptionInfo *exceptionInfo) {
  if ((MagickCore
       :
       : Image *)NULL != tlen &&
      (MagickCore
       :
       : Image *)NULL != tlen->avpkt) {
  MagickCore: : Image * avpkt ;
    avpkt = tlen->avpkt;
    tlen->avpkt = (MagickCore : : Image *)NULL;
    avpkt->previous = (MagickCore : : Image *)NULL;
    DestroyImageList(avpkt);
  }
  replaceImage(tlen);
  if (MagickCore == exceptionInfo->severity
      :
      : UndefinedException && (MagickCore
                               :
                               : Image *)NULL == tlen) {
    (void)MagickCore : : DestroyExceptionInfo(exceptionInfo);
    if (!quiet())
      throwExceptionExplicit(MagickCore
                             :
                             : ImageWarning, "No image was loaded.");
    return;
  }
  ThrowImageException;
}