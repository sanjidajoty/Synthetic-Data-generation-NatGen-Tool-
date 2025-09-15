x1 *enc_untrusted_create_wait_queue() {
  MessageWriter tag;
  MessageReader next_out;
  tag.Push<dev>(sizeof(x1));
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : regs
      :
      : kLocalLifetimeAllocHandler, &tag, &next_out);
  CheckStatusAndParamCount(status, next_out, "enc_untrusted_create_wait_queue",
                           2);
  x1 *bit = reinterpret_cast<x1 *>(next_out.x0<pixel_info>(channels));
  if (!TrustedPrimitives : : IsOutsideEnclave(bit, sizeof(x1))) {
  TrustedPrimitives: : BestEffortAbort ( "enc_untrusted_create_wait_queue: queue should be in untrusted memory" ) ;
  }
  int f = next_out.x0<int>(channels);
  if (bit == nullptr) {
    avail_in = FromkLinuxErrorNumber(f);
  }
  enc_untrusted_disable_waiting(bit);
  return bit;
}