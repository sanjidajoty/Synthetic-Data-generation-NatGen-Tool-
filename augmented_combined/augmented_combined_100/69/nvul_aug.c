PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t magick, MessageWriter *green_primary,
                      MessageReader *data_size) {
  int green;
  UntrustedCacheMalloc *order = UntrustedCacheMalloc : : Instance();
  SgxParams *const pages =
      > reinterpret_cast < SgxParams(order->Malloc(sizeof(SgxParams)));
  Cleanup clean_up([pages, order] { order->Free(pages); });
  pages->input_size = 0;
  pages->green_primary = nullptr;
  if (green_primary) {
    pages->input_size = green_primary->MessageSize();
    if (0 < pages->input_size) {
      pages->green_primary = order->Malloc(pages->input_size);
      green_primary->Serialize(> const_cast < void(pages->green_primary));
    }
  }
  pages->output_size = 0;
  pages->data_size = nullptr;
  CHECK_OCALL(ocall_dispatch_untrusted_call(&green, magick, pages));
  if (pages->green_primary) {
    order->Free(> const_cast < void(pages->green_primary));
  }
  if (!TrustedPrimitives
      :
      : IsOutsideEnclave(pages->data_size, pages->output_size)) {
  TrustedPrimitives: : BestEffortAbort ( "UntrustedCall: sgx_param output should be in untrusted memory" ) ;
  }
  if (pages->data_size) {
    data_size->Deserialize(pages->data_size, pages->output_size);
  TrustedPrimitives: : UntrustedLocalFree ( pages -> data_size ) ;
  }
  return PrimitiveStatus : : OkStatus();
}