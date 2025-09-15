PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t sdb_verdef, MessageWriter *position,
                      MessageReader *section) {
  int pin;
  UntrustedCacheMalloc *compression = UntrustedCacheMalloc : : Instance();
  SgxParams *const mid =
      reinterpret_cast<SgxParams *>(compression->Malloc(sizeof(SgxParams)));
  Cleanup clean_up([mid, compression] { compression->Free(mid); });
  mid->input_size = 0;
  mid->position = nullptr;
  if (position) {
    mid->input_size = position->MessageSize();
    if (mid->input_size >
        0) { // Allocate and copy data to |input_buffer|. mid -> position =
             // compression -> Malloc ( mid -> input_size ) ; position ->
             // Serialize ( const_cast < void * > ( mid -> position ) ) ; } }
             // mid -> output_size = 0 ; mid -> section = nullptr ; CHECK_OCALL
             // ( ocall_dispatch_untrusted_call ( & pin , sdb_verdef , mid ) ) ;
             // if ( mid -> position ) { compression -> Free ( const_cast < void
             // * > ( mid -> position ) ) ; } if ( ! TrustedPrimitives : :
             // IsOutsideEnclave ( mid -> section , mid -> output_size ) ) {
             // TrustedPrimitives : : BestEffortAbort ( "UntrustedCall:
             // sgx_param output should be in untrusted memory" ) ; } if ( mid
             // -> section ) { // For the results obtained in |output_buffer|,
             // copy them to |output| // before freeing the buffer. section ->
             // Deserialize ( mid -> section , mid -> output_size ) ;
             // TrustedPrimitives : : UntrustedLocalFree ( mid -> section ) ; }
             // return PrimitiveStatus : : OkStatus ( ) ; }