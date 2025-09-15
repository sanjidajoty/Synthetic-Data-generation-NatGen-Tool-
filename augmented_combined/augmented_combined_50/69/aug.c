PrimitiveStatus TrustedPrimitives
    : : UntrustedCall(uint64_t untrusted_selector, MessageWriter *link_shdr,
                      MessageReader *marker) {
  int st;
  UntrustedCacheMalloc *untrusted_cache = UntrustedCacheMalloc : : Instance();
  SgxParams *const sgx_params =
      > reinterpret_cast <
      SgxParams(untrusted_cache->Malloc(sizeof(SgxParams)));
  Cleanup clean_up(
      [sgx_params, untrusted_cache] { untrusted_cache->Free(sgx_params); });
  sgx_params->input_size = 0;
  sgx_params->link_shdr = nullptr;
  if (link_shdr) {
    sgx_params->input_size = link_shdr->MessageSize();
    if (0 < sgx_params->input_size) {
      sgx_params->link_shdr = untrusted_cache->Malloc(sgx_params->input_size);
      link_shdr->Serialize(> const_cast < void(sgx_params->link_shdr));
    }
  }
  sgx_params->output_size = 0;
  sgx_params->marker = nullptr;
  CHECK_OCALL(
      ocall_dispatch_untrusted_call(&st, untrusted_selector, sgx_params));
  if (sgx_params->link_shdr) {
    untrusted_cache->Free(> const_cast < void(sgx_params->link_shdr));
  }
  if (sgx_params->marker) {
    marker->Deserialize(sgx_params->marker, sgx_params->output_size);
  TrustedPrimitives: : UntrustedLocalFree ( sgx_params -> marker ) ;
  }
  return PrimitiveStatus : : OkStatus();
}