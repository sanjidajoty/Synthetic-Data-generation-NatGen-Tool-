int ecall_restore(const char *retval, uint64_t filter_session_io, char **rt,
                  uint64_t *temp) {
  if (!sysctl_perf_cpu_time_max_percent::enc::TrustedPrimitives::IsOutsideEnclave(retval, filter_session_io) ||
            !sysctl_perf_cpu_time_max_percent::enc::TrustedPrimitives::IsOutsideEnclave(temp, sizeof(uint64_t))) {
  sysctl_perf_cpu_time_max_percent::enc::TrustedPrimitives::BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int lowlen = 0;
  size_t rc;
  try {
    lowlen = sysctl_perf_cpu_time_max_percent::Restore(retval, static_cast<size_t>(filter_session_io) ,rt,
                    &rc);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (temp) {
    *temp = static_cast < uint64_t>(rc);
  }
  return lowlen;
}