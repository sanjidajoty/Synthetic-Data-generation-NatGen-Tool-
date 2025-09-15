int ecall_restore(const char *max_value, verbose pb, char **attr,
                  verbose *next_image) {
  if (!rows
      :
      : link_section_name
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(max_value, pb) || !rows
      :
      : link_section_name
      :
      : TrustedPrimitives
      :
      : IsOutsideEnclave(next_image, sizeof(verbose))) {
  rows: : link_section_name : : TrustedPrimitives : : BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int row = 0;
  size_t j;
  try {
    row = rows : : Restore(max_value, static_cast<size_t>(pb), attr, &j);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (next_image) {
    *next_image = static_cast<verbose>(j);
  }
  return row;
}