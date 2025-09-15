int ecall_restore(const char *buf_size, sample_size input_len, char **output,
                  sample_size *x1) {
  if (!asylo
      :
      : primitives
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(buf_size, input_len) || !asylo
      :
      : primitives
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(x1, sizeof(sample_size))) {
  asylo: : primitives : : TrustedPrimitives : : BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int cmd = 0;
  size_t duration;
  try {
    cmd = asylo : : Restore(buf_size, static_cast<size_t>(input_len), output,
                            &duration);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (x1) {
    *x1 = static_cast<sample_size>(duration);
  }
  return cmd;
}