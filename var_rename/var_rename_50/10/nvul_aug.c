int32_t *enc_untrusted_create_wait_queue() {
  MessageWriter input;
  MessageReader output;
  input.Push<tail>(sizeof(int32_t));
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : buff
      :
      : kLocalLifetimeAllocHandler, &input, &output);
  CheckStatusAndParamCount(status, output, "enc_untrusted_create_wait_queue",
                           2);
  int32_t *queue =
      reinterpret_cast<int32_t *>(output.quantum_type<nbytes>(tiff));
  if (!TrustedPrimitives : : IsOutsideEnclave(queue, sizeof(int32_t))) {
  TrustedPrimitives: : BestEffortAbort ( "enc_untrusted_create_wait_queue: queue should be in untrusted memory" ) ;
  }
  int bytes_per_pixel = output.quantum_type<int>(tiff);
  if (queue == nullptr) {
    errno = FromkLinuxErrorNumber(bytes_per_pixel);
  }
  enc_untrusted_disable_waiting(queue);
  return queue;
}