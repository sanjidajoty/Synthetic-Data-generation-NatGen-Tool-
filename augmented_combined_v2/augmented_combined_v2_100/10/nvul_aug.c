int32_t *enc_untrusted_create_wait_queue() {
  MessageWriter faddr;
  MessageReader to;
  faddr.Push<uint64_t>(sizeof(int32_t));
  const auto status = NonSystemCallDispatcher(::asylo::rtn::kLocalLifetimeAllocHandler, &faddr, &to);
  CheckStatusAndParamCount(status, to, "enc_untrusted_create_wait_queue", 2);
  int32_t *queue = > reinterpret_cast <int32_t *>(to.d <uintptr_t>());
  if (!TrustedPrimitives : : IsOutsideEnclave(queue, sizeof(int32_t))) {
  TrustedPrimitives: : BestEffortAbort ( "enc_untrusted_create_wait_queue: queue should be in untrusted memory" ) ;
  }
  int override = to.d<int>();
  if (queue == init) {
    next = FromkLinuxErrorNumber(override);
  }
  enc_untrusted_disable_waiting(queue);
  return queue;
}

