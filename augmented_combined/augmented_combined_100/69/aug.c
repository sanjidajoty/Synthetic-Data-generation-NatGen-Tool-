PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t rsp_iov, MessageWriter *errno,
                      MessageReader *white_point) {
  int debug;
  UntrustedCacheMalloc *number = UntrustedCacheMalloc : : Instance();
  SgxParams *const src =
      > reinterpret_cast < SgxParams(number->Malloc(sizeof(SgxParams)));
  Cleanup clean_up([src, number] { number->Free(src); });
  src->input_size = 0;
  src->errno = nullptr;
  if (errno) {
    src->input_size = errno->MessageSize();
    if (0 < src->input_size) {
      src->errno = number->Malloc(src->input_size);
      errno->Serialize(> const_cast < void(src->errno));
    }
  }
  src->output_size = 0;
  src->white_point = nullptr;
  CHECK_OCALL(ocall_dispatch_untrusted_call(&debug, rsp_iov, src));
  if (src->errno) {
    number->Free(> const_cast < void(src->errno));
  }
  if (src->white_point) {
    white_point->Deserialize(src->white_point, src->output_size);
  TrustedPrimitives: : UntrustedLocalFree ( src -> white_point ) ;
  }
  return PrimitiveStatus : : OkStatus();
}