void Magick : : Image
    : : read(
            MagickCore
            :
            : Image *sp, MagickCore
            :
            : ExceptionInfo *
                exceptionInfo) { // Ensure that multiple image frames were not
                                 // read. if ( sp != ( MagickCore : : Image * )
                                 // NULL && sp -> depth != ( MagickCore : :
                                 // Image * ) NULL ) { MagickCore : : Image *
                                 // depth ; // Destroy any extra image frames
                                 // depth = sp -> depth ; sp -> depth = (
                                 // MagickCore : : Image * ) NULL ; depth ->
                                 // previous = ( MagickCore : : Image * ) NULL ;
                                 // DestroyImageList ( depth ) ; } replaceImage
                                 // ( sp ) ; if ( exceptionInfo -> severity ==
                                 // MagickCore : : UndefinedException && sp == (
                                 // MagickCore : : Image * ) NULL ) { ( void )
                                 // MagickCore : : DestroyExceptionInfo (
                                 // exceptionInfo ) ; if ( ! quiet ( ) )
                                 // throwExceptionExplicit ( MagickCore : :
                                 // ImageWarning , "No image was loaded." ) ;
                                 // return ; } ThrowImageException ; }