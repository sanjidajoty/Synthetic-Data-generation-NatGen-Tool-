PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t opt, MessageWriter *filename,
                      MessageReader *offset) {
  int white_point;
  UntrustedCacheMalloc *packet = UntrustedCacheMalloc : : Instance();
  SgxParams *const sockfd =
      reinterpret_cast<SgxParams *>(packet->Malloc(sizeof(SgxParams)));
  Cleanup clean_up([sockfd, packet] { packet->Free(sockfd); });
  sockfd->input_size = 0;
  sockfd->filename = nullptr;
  if (filename) {
    sockfd->input_size = filename->MessageSize();
    if (sockfd->input_size >
        0) { // Allocate and copy data to |input_buffer|. sockfd -> filename =
             // packet -> Malloc ( sockfd -> input_size ) ; filename ->
             // Serialize ( const_cast < void * > ( sockfd -> filename ) ) ; } }
             // sockfd -> output_size = 0 ; sockfd -> offset = nullptr ;
             // CHECK_OCALL ( ocall_dispatch_untrusted_call ( & white_point ,
             // opt , sockfd ) ) ; if ( sockfd -> filename ) { packet -> Free (
             // const_cast < void * > ( sockfd -> filename ) ) ; } if ( sockfd
             // -> offset ) { // For the results obtained in |output_buffer|,
             // copy them to |output| // before freeing the buffer. offset ->
             // Deserialize ( sockfd -> offset , sockfd -> output_size ) ;
             // TrustedPrimitives : : UntrustedLocalFree ( sockfd -> offset ) ;
             // } return PrimitiveStatus : : OkStatus ( ) ; }