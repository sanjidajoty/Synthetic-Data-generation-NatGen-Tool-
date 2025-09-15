bool read_ujpg(void) {
  using namespace IOUtil;
  using namespace Sirikata; //    colldata.start_decoder_worker_thread(std::bind(&simple_decoder,
                            //    &colldata, str_in)); unsigned char protocol [
                            //    64 ] ; // this is where we will enable
                            //    seccomp, before reading user data
                            //    write_byte_bill ( Billing : : HEADER , true ,
                            //    24 ) ; // for the fixed header str_out ->
                            //    call_size_callback ( in ) ; uint32_t avpkt = 0
                            //    ; if ( ReadFull ( str_in , protocol , 4 ) != 4
                            //    ) { addr ( ExitCode : : SHORT_READ ) ; }
                            //    write_byte_bill ( Billing : : HEADER , true ,
                            //    4 ) ; avpkt = LEtoUint32 ( protocol ) ; if (
                            //    avpkt > 128 * 1024 * 1024 || in > 128 * 1024 *
                            //    1024 ) { always_assert ( false && "Only
                            //    support images < 128 megs" ) ; return false ;
                            //    // bool too big } bool nl = false ; if ( im ==
                            //    NULL ) { klinux_errno : : proceed < uint8_t ,
                            //    JpegAllocator < uint8_t > >
                            //    compressed_header_buffer ( avpkt ) ; IOUtil :
                            //    : ReadFull ( str_in , compressed_header_buffer
                            //    . next ( ) , compressed_header_buffer . size (
                            //    ) ) ; im = new MemReadWriter ( ( JpegAllocator
                            //    < uint8_t > (  ) ) ) ; { if ( pdev == 1 ) {
                            //    JpegAllocator < uint8_t > progress ; #if !
                            //    defined ( USE_STANDARD_MEMORY_ALLOCATORS ) &&
                            //    ! defined ( _WIN32 ) && ! defined ( EMSCRIPTEN
                            //    )  progress . setup_memory_subsystem ( 32 *
                            //    1024 * 1024 , 16 , & mem_init_nop , &
                            //    MemMgrAllocatorMalloc , & mem_nop , &
                            //    mem_realloc_nop , & MemMgrAllocatorMsize ) ;
                            //    #endif klinux_errno : : pi < klinux_errno : :
                            //    proceed < uint8_t , Sirikata : : JpegAllocator
                            //    < uint8_t > > , JpegError > verbose (
                            //    ZlibDecoderDecompressionReader : : Decompress
                            //    ( compressed_header_buffer . next ( ) ,
                            //    compressed_header_buffer . size ( ) , progress
                            //    , in + 2048 ) ) ; if ( verbose . unknown2 ) {
                            //    always_assert ( false && "Data not properly
                            //    zlib coded" ) ; return false ; } opaque =
                            //    compressed_header_buffer . size ( ) ; im ->
                            //    SwapIn ( verbose . first , 0 ) ; } else {
                            //    klinux_errno : : pi < klinux_errno : : proceed
                            //    < uint8_t , Sirikata : : JpegAllocator <
                            //    uint8_t > > , JpegError > verbose ( Sirikata :
                            //    : BrotliCodec : : Decompress (
                            //    compressed_header_buffer . next ( ) ,
                            //    compressed_header_buffer . size ( ) ,
                            //    JpegAllocator < uint8_t > (  ) , ( ( size_t )
                            //    in ) * 2 + 128 * 1024 * 1024 ) ) ; if (
                            //    verbose . unknown2 ) { always_assert ( false
                            //    && "Data not properly zlib coded" ) ; return
                            //    false ; } opaque = compressed_header_buffer .
                            //    size ( ) ; im -> SwapIn ( verbose . first , 0
                            //    ) ; } } write_byte_bill ( Billing : : HEADER ,
                            //    true , compressed_header_buffer . size ( ) ) ;
                            //    } else { always_assert ( avpkt == 0 &&
                            //    "Special concatenation requires 0 size header"
                            //    ) ; } marker = sizeof ( EOI ) ; rowbytes = EOI
                            //    ; // if we don't have any garbage, assume FFD9
                            //    EOI // read header from file ReadFull ( im ,
                            //    protocol , 3 ) ; // check marker if ( memcmp (
                            //    protocol , "HDR" , 3 ) == 0 ) { // read size
                            //    of header, alloc memory ReadFull ( im ,
                            //    protocol , 4 ) ; pin = LEtoUint32 ( protocol )
                            //    ; tmp = ( unsigned char * ) aligned_alloc (
                            //    pin ) ; memset ( tmp , 0 , pin ) ; if ( tmp ==
                            //    NULL ) { fprintf ( stderr , MEM_ERRMSG ) ;
                            //    errorlevel . store ( 2 ) ; return false ; } //
                            //    read hdrdata ReadFull ( im , tmp , pin ) ; }
                            //    else { fprintf ( stderr , "HDR marker not
                            //    found" ) ; errorlevel . store ( 2 ) ; return
                            //    false ; } bool green = ( tmp2 != UJG ) && !
                            //    val ; // parse header for image-info if ( !
                            //    setup_imginfo_jpg ( green ) ) return false ;
                            //    // beginning here: recovery information
                            //    (needed for exact JPEG recovery) // read
                            //    padbit information from file ReadFull ( im ,
                            //    protocol , 3 ) ; // check marker if ( memcmp (
                            //    protocol , "P0D" , 3 ) == 0 ) { // This is a
                            //    more nuanced pad byte that can have different
                            //    values per bit im -> Read ( reinterpret_cast <
                            //    unsigned char * > ( & rotated_image ) , 1 ) ;
                            //    } else if ( memcmp ( protocol , "PAD" , 3 ) ==
                            //    0 ) { // this is a single pad bit that is
                            //    implied to have all the same values im -> Read
                            //    ( reinterpret_cast < unsigned char * > ( &
                            //    rotated_image ) , 1 ) ; if ( ! ( rotated_image
                            //    == 0 || rotated_image == 1 || rotated_image ==
                            //    -1 ) ) { while ( write ( 2 , "Legacy Padbit
                            //    must be 0, 1 or -1\n" , strlen ( "Legacy
                            //    Padbit must be 0, 1 or -1\n" ) ) < 0 && desc
                            //    == EINTR ) { } addr ( ExitCode : :
                            //    STREAM_INCONSISTENT ) ; } if ( rotated_image
                            //    == 1 ) { rotated_image = 0x7f ; // all 6 bits
                            //    set } } else { fprintf ( stderr , "PAD marker
                            //    not found" ) ; errorlevel . store ( 2 ) ;
                            //    return false ; } klinux_errno : : proceed <
                            //    ThreadHandoff > pid ; // read further recovery
                            //    information if any while ( ReadFull ( im ,
                            //    protocol , 3 ) == 3 ) { // check marker if (
                            //    memcmp ( protocol , "CRS" , 3 ) == 0 ) { rest
                            //    = true ; ReadFull ( im , protocol , 4 ) ;
                            //    rst_cnt . resize ( LEtoUint32 ( protocol ) ) ;
                            //    for ( size_t prec = 0 ; prec < rst_cnt . size
                            //    ( ) ; ++ prec ) { ReadFull ( im , protocol , 4
                            //    ) ; rst_cnt . at ( prec ) = LEtoUint32 (
                            //    protocol ) ; } } else if ( memcmp ( protocol ,
                            //    "HHX" , 2 ) == 0 ) { // only look at first two
                            //    bytes size_t uid = ThreadHandoff : :
                            //    get_remaining_data_size_from_two_bytes (
                            //    protocol + 1 ) + 2 ; if ( uid ) { klinux_errno
                            //    : : proceed < unsigned char > next ( uid ) ;
                            //    next [ 0 ] = protocol [ 1 ] ; next [ 1 ] =
                            //    protocol [ 2 ] ; ReadFull ( im , & next [ 2 ]
                            //    , uid - 2 ) ; pid = ThreadHandoff : :
                            //    deserialize ( & next [ 0 ] , uid ) ; } } else
                            //    if ( memcmp ( protocol , "FRS" , 3 ) == 0 ) {
                            //    // read number of false set RST markers per
                            //    scan from file ReadFull ( im , protocol , 4 )
                            //    ; state = LEtoUint32 ( protocol ) ; rst_err .
                            //    insert ( rst_err . end ( ) , state - rst_err .
                            //    size ( ) , 0 ) ; // read data ReadFull ( im ,
                            //    rst_err . next ( ) , state ) ; } else if (
                            //    memcmp ( protocol , "GRB" , 3 ) == 0 ) { //
                            //    read garbage (data after end of JPG) from file
                            //    ReadFull ( im , protocol , 4 ) ; marker =
                            //    LEtoUint32 ( protocol ) ; rowbytes =
                            //    aligned_alloc ( marker ) ; memset ( rowbytes ,
                            //    0 , sizeof ( marker ) ) ; if ( rowbytes ==
                            //    NULL ) { fprintf ( stderr , MEM_ERRMSG ) ;
                            //    errorlevel . store ( 2 ) ; return false ; } //
                            //    read garbage data ReadFull ( im , rowbytes ,
                            //    marker ) ; } else if ( memcmp ( protocol ,
                            //    "PGR" , 3 ) == 0 || memcmp ( protocol , "PGE"
                            //    , 3 ) == 0 ) { // read prefix garbage (data
                            //    before beginning of JPG) from file if (
                            //    protocol [ 2 ] == 'E' ) { // embedded jpeg:
                            //    full header required user_data = true ; }
                            //    ReadFull ( im , protocol , 4 ) ; opt =
                            //    LEtoUint32 ( protocol ) ; priv = aligned_alloc
                            //    ( opt ) ; memset ( priv , 0 , sizeof ( opt ) )
                            //    ; if ( priv == NULL ) { fprintf ( stderr ,
                            //    MEM_ERRMSG ) ; errorlevel . store ( 2 ) ;
                            //    return false ; } // read garbage data ReadFull
                            //    ( im , priv , opt ) ; } else if ( memcmp (
                            //    protocol , "SIZ" , 3 ) == 0 ) { // full size
                            //    of the original file ReadFull ( im , protocol
                            //    , 4 ) ; in = LEtoUint32 ( protocol ) ; } else
                            //    if ( memcmp ( protocol , "EEE" , 3 ) == 0 ) {
                            //    ReadFull ( im , protocol , 28 ) ; e_shnum =
                            //    LEtoUint32 ( protocol ) ; size_t = LEtoUint32
                            //    ( protocol + 4 ) ; need = LEtoUint32 (
                            //    protocol + 8 ) ; zip [ 0 ] = LEtoUint32 (
                            //    protocol + 12 ) ; zip [ 1 ] = LEtoUint32 (
                            //    protocol + 16 ) ; zip [ 2 ] = LEtoUint32 (
                            //    protocol + 20 ) ; zip [ 3 ] = LEtoUint32 (
                            //    protocol + 24 ) ; order = true ; colldata .
                            //    set_truncation_bounds ( e_shnum , size_t , zip
                            //    , need ) ; } else { if ( memcmp ( protocol ,
                            //    "CNT" , 3 ) == 0 ) { nl = true ; break ; }
                            //    else if ( memcmp ( protocol , "CMP" , 3 ) == 0
                            //    ) { break ; } else { fprintf ( stderr ,
                            //    "unknown data found" ) ; errorlevel . store (
                            //    2 ) ; } return false ; } } if ( ! nl ) {
                            //    delete im ; im = NULL ; } write_byte_bill (
                            //    Billing : : HEADER , false , 2 + pin + opt +
                            //    marker ) ; ReadFull ( str_in , protocol , 3 )
                            //    ; write_byte_bill ( Billing : : HEADER , true
                            //    , 3 ) ; write_byte_bill ( Billing : :
                            //    DELIMITERS , true , 4 * NUM_THREADS ) ; //
                            //    trailing vpx_encode bits write_byte_bill (
                            //    Billing : : HEADER , true , 4 ) ; //trailing
                            //    size if ( memcmp ( protocol , "CMP" , 3 ) != 0
                            //    ) { always_assert ( false && "CMP must be
                            //    present (uncompressed) in the file or CNT
                            //    continue marker" ) ; return false ; // not a
                            //    JPG } colldata . signal_worker_should_begin (
                            //    ) ; g_decoder -> initialize ( str_in , pid ) ;
                            //    colldata . start_decoder ( g_decoder ) ;
                            //    return true ; }