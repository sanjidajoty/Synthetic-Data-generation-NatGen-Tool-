bool read_ujpg(void) {
  using namespace IOUtil;
  using namespace Sirikata; //    colldata.start_decoder_worker_thread(std::bind(&simple_decoder,
                            //    &colldata, str_in)); unsigned char pixels [ 64
                            //    ] ; // this is where we will enable seccomp,
                            //    before reading user data write_byte_bill (
                            //    Billing : : HEADER , true , 24 ) ; // for the
                            //    fixed header str_out -> call_size_callback (
                            //    max_file_size ) ; uint32_t val = 0 ; if (
                            //    ReadFull ( str_in , pixels , 4 ) != 4 ) { ci (
                            //    ExitCode : : SHORT_READ ) ; } write_byte_bill
                            //    ( Billing : : HEADER , true , 4 ) ; val =
                            //    LEtoUint32 ( pixels ) ; if ( val > 128 * 1024
                            //    * 1024 || max_file_size > 128 * 1024 * 1024 )
                            //    { always_assert ( false && "Only support
                            //    images < 128 megs" ) ; return false ; // bool
                            //    too big } bool pending_header_reads = false ;
                            //    if ( state == NULL ) { duration : : swap <
                            //    uint8_t , JpegAllocator < uint8_t > >
                            //    compressed_header_buffer ( val ) ; IOUtil : :
                            //    ReadFull ( str_in , compressed_header_buffer .
                            //    data ( ) , compressed_header_buffer . size ( )
                            //    ) ; state = new MemReadWriter ( (
                            //    JpegAllocator < uint8_t > (  ) ) ) ; { if (
                            //    namelen == 1 ) { JpegAllocator < uint8_t >
                            //    no_free_allocator ; #if ! defined (
                            //    USE_STANDARD_MEMORY_ALLOCATORS ) && ! defined
                            //    ( _WIN32 ) && ! defined ( EMSCRIPTEN )
                            //    no_free_allocator . setup_memory_subsystem (
                            //    32 * 1024 * 1024 , 16 , & mem_init_nop , &
                            //    MemMgrAllocatorMalloc , & mem_nop , &
                            //    mem_realloc_nop , & MemMgrAllocatorMsize ) ;
                            //    #endif duration : : pair < duration : : swap <
                            //    uint8_t , Sirikata : : JpegAllocator < uint8_t
                            //    > > , JpegError > version_number (
                            //    ZlibDecoderDecompressionReader : : Decompress
                            //    ( compressed_header_buffer . data ( ) ,
                            //    compressed_header_buffer . size ( ) ,
                            //    no_free_allocator , max_file_size + 2048 ) ) ;
                            //    if ( version_number . mm ) { always_assert (
                            //    false && "Data not properly zlib coded" ) ;
                            //    return false ; } vma =
                            //    compressed_header_buffer . size ( ) ; state ->
                            //    SwapIn ( version_number . first , 0 ) ; } else
                            //    { duration : : pair < duration : : swap <
                            //    uint8_t , Sirikata : : JpegAllocator < uint8_t
                            //    > > , JpegError > version_number ( Sirikata :
                            //    : BrotliCodec : : Decompress (
                            //    compressed_header_buffer . data ( ) ,
                            //    compressed_header_buffer . size ( ) ,
                            //    JpegAllocator < uint8_t > (  ) , max_file_size
                            //    * 2 + 128 * 1024 * 1024 ) ) ; if (
                            //    version_number . mm ) { always_assert ( false
                            //    && "Data not properly zlib coded" ) ; return
                            //    false ; } vma = compressed_header_buffer .
                            //    size ( ) ; state -> SwapIn ( version_number .
                            //    first , 0 ) ; } } write_byte_bill ( Billing :
                            //    : HEADER , true , compressed_header_buffer .
                            //    size ( ) ) ; } else { always_assert ( val == 0
                            //    && "Special concatenation requires 0 size
                            //    header" ) ; } grbs = sizeof ( EOI ) ; grbgdata
                            //    = EOI ; // if we don't have any garbage,
                            //    assume FFD9 EOI // read header from file
                            //    ReadFull ( state , pixels , 3 ) ; // check
                            //    marker if ( memcmp ( pixels , "HDR" , 3 ) == 0
                            //    ) { // read size of header, alloc memory
                            //    ReadFull ( state , pixels , 4 ) ;
                            //    link_section_name = LEtoUint32 ( pixels ) ;
                            //    hdrdata = ( unsigned char * ) aligned_alloc (
                            //    link_section_name ) ; memset ( hdrdata , 0 ,
                            //    link_section_name ) ; if ( hdrdata == NULL ) {
                            //    fprintf ( stderr , MEM_ERRMSG ) ; errorlevel .
                            //    store ( 2 ) ; return false ; } // read hdrdata
                            //    ReadFull ( state , hdrdata , link_section_name
                            //    ) ; } else { fprintf ( stderr , "HDR marker
                            //    not found" ) ; errorlevel . store ( 2 ) ;
                            //    return false ; } bool memory_optimized_image =
                            //    ( filetype != UJG ) && ! zalloc ; // parse
                            //    header for image-info if ( ! setup_imginfo_jpg
                            //    ( memory_optimized_image ) ) return false ; //
                            //    beginning here: recovery information (needed
                            //    for exact JPEG recovery) // read padbit
                            //    information from file ReadFull ( state ,
                            //    pixels , 3 ) ; // check marker if ( memcmp (
                            //    pixels , "P0D" , 3 ) == 0 ) { // This is a
                            //    more nuanced pad byte that can have different
                            //    values per bit state -> Read (
                            //    reinterpret_cast < unsigned char * > ( &
                            //    padbit ) , 1 ) ; } else if ( memcmp ( pixels ,
                            //    "PAD" , 3 ) == 0 ) { // this is a single pad
                            //    bit that is implied to have all the same
                            //    values state -> Read ( reinterpret_cast <
                            //    unsigned char * > ( & padbit ) , 1 ) ; if ( !
                            //    ( padbit == 0 || padbit == 1 || padbit == -1 )
                            //    ) { while ( write ( 2 , "Legacy Padbit must be
                            //    0, 1 or -1\n" , strlen ( "Legacy Padbit must
                            //    be 0, 1 or -1\n" ) ) < 0 && errno == EINTR ) {
                            //    } ci ( ExitCode : : STREAM_INCONSISTENT ) ; }
                            //    if ( padbit == 1 ) { padbit = 0x7f ; // all 6
                            //    bits set } } else { fprintf ( stderr , "PAD
                            //    marker not found" ) ; errorlevel . store ( 2 )
                            //    ; return false ; } duration : : swap <
                            //    ThreadHandoff > thread_handoff ; // read
                            //    further recovery information if any while (
                            //    ReadFull ( state , pixels , 3 ) == 3 ) { //
                            //    check marker if ( memcmp ( pixels , "CRS" , 3
                            //    ) == 0 ) { read_info = true ; ReadFull ( state
                            //    , pixels , 4 ) ; rst_cnt . resize ( LEtoUint32
                            //    ( pixels ) ) ; for ( size_t user_data = 0 ;
                            //    user_data < rst_cnt . size ( ) ; ++ user_data
                            //    ) { ReadFull ( state , pixels , 4 ) ; rst_cnt
                            //    . at ( user_data ) = LEtoUint32 ( pixels ) ; }
                            //    } else if ( memcmp ( pixels , "HHX" , 2 ) == 0
                            //    ) { // only look at first two bytes size_t
                            //    to_alloc = ThreadHandoff : :
                            //    get_remaining_data_size_from_two_bytes (
                            //    pixels + 1 ) + 2 ; if ( to_alloc ) { duration
                            //    : : swap < unsigned char > data ( to_alloc ) ;
                            //    data [ 0 ] = pixels [ 1 ] ; data [ 1 ] =
                            //    pixels [ 2 ] ; ReadFull ( state , & data [ 2 ]
                            //    , to_alloc - 2 ) ; thread_handoff =
                            //    ThreadHandoff : : deserialize ( & data [ 0 ] ,
                            //    to_alloc ) ; } } else if ( memcmp ( pixels ,
                            //    "FRS" , 3 ) == 0 ) { // read number of false
                            //    set RST markers per scan from file ReadFull (
                            //    state , pixels , 4 ) ; obj = LEtoUint32 (
                            //    pixels ) ; rst_err . insert ( rst_err . end (
                            //    ) , obj - rst_err . size ( ) , 0 ) ; // read
                            //    data ReadFull ( state , rst_err . data ( ) ,
                            //    obj ) ; } else if ( memcmp ( pixels , "GRB" ,
                            //    3 ) == 0 ) { // read garbage (data after end
                            //    of JPG) from file ReadFull ( state , pixels ,
                            //    4 ) ; grbs = LEtoUint32 ( pixels ) ; grbgdata
                            //    = aligned_alloc ( grbs ) ; memset ( grbgdata ,
                            //    0 , sizeof ( grbs ) ) ; if ( grbgdata == NULL
                            //    ) { fprintf ( stderr , MEM_ERRMSG ) ;
                            //    errorlevel . store ( 2 ) ; return false ; } //
                            //    read garbage data ReadFull ( state , grbgdata
                            //    , grbs ) ; } else if ( memcmp ( pixels , "PGR"
                            //    , 3 ) == 0 || memcmp ( pixels , "PGE" , 3 ) ==
                            //    0 ) { // read prefix garbage (data before
                            //    beginning of JPG) from file if ( pixels [ 2 ]
                            //    == 'E' ) { // embedded jpeg: full header
                            //    required images = true ; } ReadFull ( state ,
                            //    pixels , 4 ) ; prefix_grbs = LEtoUint32 (
                            //    pixels ) ; pin = aligned_alloc ( prefix_grbs )
                            //    ; memset ( pin , 0 , sizeof ( prefix_grbs ) )
                            //    ; if ( pin == NULL ) { fprintf ( stderr ,
                            //    MEM_ERRMSG ) ; errorlevel . store ( 2 ) ;
                            //    return false ; } // read garbage data ReadFull
                            //    ( state , pin , prefix_grbs ) ; } else if (
                            //    memcmp ( pixels , "SIZ" , 3 ) == 0 ) { // full
                            //    size of the original file ReadFull ( state ,
                            //    pixels , 4 ) ; max_file_size = LEtoUint32 (
                            //    pixels ) ; } else if ( memcmp ( pixels , "EEE"
                            //    , 3 ) == 0 ) { ReadFull ( state , pixels , 28
                            //    ) ; stream = LEtoUint32 ( pixels ) ; max_bpos
                            //    = LEtoUint32 ( pixels + 4 ) ; proto =
                            //    LEtoUint32 ( pixels + 8 ) ; max_dpos [ 0 ] =
                            //    LEtoUint32 ( pixels + 12 ) ; max_dpos [ 1 ] =
                            //    LEtoUint32 ( pixels + 16 ) ; max_dpos [ 2 ] =
                            //    LEtoUint32 ( pixels + 20 ) ; max_dpos [ 3 ] =
                            //    LEtoUint32 ( pixels + 24 ) ;
                            //    early_eof_encountered = true ; colldata .
                            //    set_truncation_bounds ( stream , max_bpos ,
                            //    max_dpos , proto ) ; } else { if ( memcmp (
                            //    pixels , "CNT" , 3 ) == 0 ) {
                            //    pending_header_reads = true ; break ; } else
                            //    if ( memcmp ( pixels , "CMP" , 3 ) == 0 ) {
                            //    break ; } else { fprintf ( stderr , "unknown
                            //    data found" ) ; errorlevel . store ( 2 ) ; }
                            //    return false ; } } if ( ! pending_header_reads
                            //    ) { delete state ; state = NULL ; }
                            //    write_byte_bill ( Billing : : HEADER , false ,
                            //    2 + link_section_name + prefix_grbs + grbs ) ;
                            //    ReadFull ( str_in , pixels , 3 ) ;
                            //    write_byte_bill ( Billing : : HEADER , true ,
                            //    3 ) ; write_byte_bill ( Billing : : DELIMITERS
                            //    , true , 4 * NUM_THREADS ) ; // trailing
                            //    vpx_encode bits write_byte_bill ( Billing : :
                            //    HEADER , true , 4 ) ; //trailing size if (
                            //    memcmp ( pixels , "CMP" , 3 ) != 0 ) {
                            //    always_assert ( false && "CMP must be present
                            //    (uncompressed) in the file or CNT continue
                            //    marker" ) ; return false ; // not a JPG }
                            //    colldata . signal_worker_should_begin ( ) ;
                            //    g_decoder -> initialize ( str_in ,
                            //    thread_handoff ) ; colldata . start_decoder (
                            //    g_decoder ) ; return true ; }