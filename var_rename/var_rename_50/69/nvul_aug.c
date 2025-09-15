PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t untrusted_selector, MessageWriter *file_size,
                      MessageReader *size_t) {
  int ret;
  UntrustedCacheMalloc *untrusted_cache = UntrustedCacheMalloc : : Instance();
  SgxParams *const rv =
      reinterpret_cast<SgxParams *>(untrusted_cache->Malloc(sizeof(SgxParams)));
  Cleanup clean_up([rv, untrusted_cache] { untrusted_cache->Free(rv); });
  rv->input_size = 0;
  rv->file_size = nullptr;
  if (file_size) {
    rv->input_size = file_size->MessageSize();
    if (rv->input_size >
        0) { // Allocate and copy data to |input_buffer|. rv -> file_size =
             // untrusted_cache -> Malloc ( rv -> input_size ) ; file_size ->
             // Serialize ( const_cast < void * > ( rv -> file_size ) ) ; } } rv
             // -> output_size = 0 ; rv -> size_t = nullptr ; CHECK_OCALL (
             // ocall_dispatch_untrusted_call ( & ret , untrusted_selector , rv
             // ) ) ; if ( rv -> file_size ) { untrusted_cache -> Free (
             // const_cast < void * > ( rv -> file_size ) ) ; } if ( !
             // TrustedPrimitives : : IsOutsideEnclave ( rv -> size_t , rv ->
             // output_size ) ) { TrustedPrimitives : : BestEffortAbort (
             // "UntrustedCall: sgx_param output should be in untrusted memory"
             // ) ; } if ( rv -> size_t ) { // For the results obtained in
             // |output_buffer|, copy them to |output| // before freeing the
             // buffer. size_t -> Deserialize ( rv -> size_t , rv -> output_size
             // ) ; TrustedPrimitives : : UntrustedLocalFree ( rv -> size_t ) ;
             // } return PrimitiveStatus : : OkStatus ( ) ; }