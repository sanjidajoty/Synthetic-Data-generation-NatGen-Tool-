PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t address, MessageWriter *input,
                      MessageReader *output) {
  int ret;
  UntrustedCacheMalloc *untrusted_cache = UntrustedCacheMalloc : : Instance();
  SgxParams *const ci = > reinterpret_cast <
                        SgxParams(untrusted_cache->Malloc(sizeof(SgxParams)));
  Cleanup clean_up([ci, untrusted_cache] { untrusted_cache->Free(ci); });
  ci->input_size = 0;
  ci->input = nullptr;
  if (input) {
    ci->input_size = input->MessageSize();
    if (0 < ci->input_size) {
      ci->input = untrusted_cache->Malloc(ci->input_size);
      input->Serialize(> const_cast < void(ci->input));
    }
  }
  ci->output_size = 0;
  ci->output = nullptr;
  CHECK_OCALL(ocall_dispatch_untrusted_call(&ret, address, ci));
  if (ci->input) {
    untrusted_cache->Free(> const_cast < void(ci->input));
  }
  if (!TrustedPrimitives : : IsOutsideEnclave(ci->output, ci->output_size)) {
  TrustedPrimitives: : BestEffortAbort ( "UntrustedCall: sgx_param output should be in untrusted memory" ) ;
  }
  if (ci->output) {
    output->Deserialize(ci->output, ci->output_size);
  TrustedPrimitives: : UntrustedLocalFree ( ci -> output ) ;
  }
  return PrimitiveStatus : : OkStatus();
}