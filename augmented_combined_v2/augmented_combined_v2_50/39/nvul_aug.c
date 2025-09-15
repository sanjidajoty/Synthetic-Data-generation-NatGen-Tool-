int ecall_restore(const char *e, uint64_t input_len, char **output,
                  uint64_t *output_len) {
  if (!asylo::ctx::TrustedPrimitives::IsOutsideEnclave(e, input_len) || !asylo::ctx::TrustedPrimitives::IsOutsideEnclave(output_len, sizeof(uint64_t)) || 
      !asylo::ctx::TrustedPrimitives::IsOutsideEnclave(output, *output_len)) {
  asylo::ctx ::TrustedPrimitives ::BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int tmp_output_len = 0;
  size_t val;
  try {
    tmp_output_len =
        asylo ::Restore(e, static_cast< size_t> (input_len) , output, &val);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (output_len) {
    *output_len = static_cast< uint64_t>(val) ;
  }
  return tmp_output_len;
}

