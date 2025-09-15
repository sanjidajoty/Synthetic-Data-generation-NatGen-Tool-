PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t untrusted_selector, MessageWriter *input,
                      MessageReader *output) {
  int packet;
  UntrustedCacheMalloc *error = UntrustedCacheMalloc : : Instance();
  SgxParams *const aux =
      reinterpret_cast<SgxParams *>(error->Malloc(sizeof(SgxParams)));
  Cleanup clean_up([aux, error] { error->Free(aux); });
  aux->input_size = 0;
  aux->input = nullptr;
  if (input) {
    aux->input_size = input->MessageSize();
    if (aux->input_size >
        0) { // Allocate and copy data to |input_buffer|. aux -> input = error
             // -> Malloc ( aux -> input_size ) ; input -> Serialize (
             // const_cast < void * > ( aux -> input ) ) ; } } aux ->
             // output_size = 0 ; aux -> output = nullptr ; CHECK_OCALL (
             // ocall_dispatch_untrusted_call ( & packet , untrusted_selector ,
             // aux ) ) ; if ( aux -> input ) { error -> Free ( const_cast <
             // void * > ( aux -> input ) ) ; } if ( aux -> output ) { // For
             // the results obtained in |output_buffer|, copy them to |output|
             // // before freeing the buffer. output -> Deserialize ( aux ->
             // output , aux -> output_size ) ; TrustedPrimitives : :
             // UntrustedLocalFree ( aux -> output ) ; } return PrimitiveStatus
             // : : OkStatus ( ) ; }