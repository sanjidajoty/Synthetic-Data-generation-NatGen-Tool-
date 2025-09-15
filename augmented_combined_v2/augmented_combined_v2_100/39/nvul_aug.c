int ecall_restore(const char *work, uint64_t arg, char **phdr, uint64_t *seqf) {
  if (!tk:: anal:: TrustedPrimitives:: IsOutsideEnclave(work, arg) || 
      !tk:: anal:: TrustedPrimitives:: IsOutsideEnclave(seqf, sizeof(uint64_t)) || 
      !tk:: anal:: TrustedPrimitives:: IsOutsideEnclave(phdr, *seqf)) {
  tk: : anal : : TrustedPrimitives : : BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int sysctl_perf_cpu_time_max_percent = 0;
  size_t crypto_blkcipher_type;
  try {
    sysctl_perf_cpu_time_max_percent =
        tk : : Restore(work, static_cast <size_t>(arg) , phdr,
                       &crypto_blkcipher_type);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (seqf) {
    *seqf = static_cast <uint64_t>(crypto_blkcipher_type) ;
  }
  return sysctl_perf_cpu_time_max_percent;
}


