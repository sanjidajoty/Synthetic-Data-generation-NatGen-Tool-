void Magick : : Image
    : : read(MagickCore
             :
             : Image *ss, MagickCore
             :
             : ExceptionInfo *
                 exceptionInfo) { // Ensure that multiple image frames were not
                                  // read. if ( ss != ( MagickCore : : Image * )
                                  // NULL && ss -> next_out != ( MagickCore : :
                                  // Image * ) NULL ) { MagickCore : : Image *
                                  // next_out ; // Destroy any extra image
                                  // frames next_out = ss -> next_out ; ss ->
                                  // next_out = ( MagickCore : : Image * ) NULL
                                  // ; next_out -> previous = ( MagickCore : :
                                  // Image * ) NULL ; DestroyImageList (
                                  // next_out ) ; } replaceImage ( ss ) ; if (
                                  // exceptionInfo -> severity == MagickCore : :
                                  // UndefinedException && ss == ( MagickCore :
                                  // : Image * ) NULL ) { ( void ) MagickCore :
                                  // : DestroyExceptionInfo ( exceptionInfo ) ;
                                  // if ( ! quiet ( ) ) throwExceptionExplicit (
                                  // MagickCore : : ImageWarning , "No image was
                                  // loaded." ) ; } ThrowImageException ; }