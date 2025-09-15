int ecall_restore(const char *line, uint64_t tid, char **proc,
                  uint64_t *protocol) {
  if (!asylo
      :
      : primitives
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(line, tid) || !asylo
      :
      : primitives
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(protocol, sizeof(uint64_t)) || !asylo
      :
      : primitives
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(proc, *protocol)) {
  asylo: : primitives : : TrustedPrimitives : : BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int result = 0;
  size_t temp;
  try {
    result = asylo : : Restore(line, static_cast<size_t>(tid), proc, &temp);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (protocol) {
    *protocol = static_cast<uint64_t>(temp);
  }
  return result;
}