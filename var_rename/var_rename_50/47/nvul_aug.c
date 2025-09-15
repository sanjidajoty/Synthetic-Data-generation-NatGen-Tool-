void Magick : : Image
    : : read(
            MagickCore
            :
            : Image *t2, MagickCore
            :
            : ExceptionInfo *
                exceptionInfo) { // Ensure that multiple image frames were not
                                 // read. if ( t2 != ( MagickCore : : Image * )
                                 // NULL && t2 -> next != ( MagickCore : : Image
                                 // * ) NULL ) { MagickCore : : Image * next ;
                                 // // Destroy any extra image frames next = t2
                                 // -> next ; t2 -> next = ( MagickCore : :
                                 // Image * ) NULL ; next -> previous = (
                                 // MagickCore : : Image * ) NULL ;
                                 // DestroyImageList ( next ) ; } replaceImage (
                                 // t2 ) ; if ( exceptionInfo -> severity ==
                                 // MagickCore : : UndefinedException && t2 == (
                                 // MagickCore : : Image * ) NULL ) { ( void )
                                 // MagickCore : : DestroyExceptionInfo (
                                 // exceptionInfo ) ; if ( ! quiet ( ) )
                                 // throwExceptionExplicit ( MagickCore : :
                                 // ImageWarning , "No image was loaded." ) ;
                                 // return ; } ThrowImageException ; }