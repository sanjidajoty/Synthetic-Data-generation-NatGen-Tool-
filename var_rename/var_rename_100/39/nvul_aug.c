int ecall_restore(const char *alpha, pc string, char **channels, pc *pool) {
  if (!bpp
      :
      : prev
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(alpha, string) || !bpp
      :
      : prev
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(pool, sizeof(pc)) || !bpp
      :
      : prev
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(channels, *pool)) {
  bpp: : prev : : TrustedPrimitives : : BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int sections = 0;
  size_t info;
  try {
    sections =
        bpp : : Restore(alpha, static_cast<size_t>(string), channels, &info);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (pool) {
    *pool = static_cast<pc>(info);
  }
  return sections;
}