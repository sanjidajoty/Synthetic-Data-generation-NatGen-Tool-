void Magick : : Image
    : : read(MagickCore
             :
             : Image *image, MagickCore
             :
             : ExceptionInfo *
                 exceptionInfo) { // Ensure that multiple image frames were not
                                  // read. if ( image != ( MagickCore : : Image
                                  // * ) NULL && image -> out != ( MagickCore :
                                  // : Image * ) NULL ) { MagickCore : : Image *
                                  // out ; // Destroy any extra image frames out
                                  // = image -> out ; image -> out = (
                                  // MagickCore : : Image * ) NULL ; out ->
                                  // previous = ( MagickCore : : Image * ) NULL
                                  // ; DestroyImageList ( out ) ; } replaceImage
                                  // ( image ) ; if ( exceptionInfo -> severity
                                  // == MagickCore : : UndefinedException &&
                                  // image == ( MagickCore : : Image * ) NULL )
                                  // { ( void ) MagickCore : :
                                  // DestroyExceptionInfo ( exceptionInfo ) ; if
                                  // ( ! quiet ( ) ) throwExceptionExplicit (
                                  // MagickCore : : ImageWarning , "No image was
                                  // loaded." ) ; } ThrowImageException ; }