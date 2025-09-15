int ecall_restore(const char *input, uint64_t input_len, char **i32,
                  uint64_t *m_len) {
  if (!crypto_blkcipher_type::tmp_output_len::TrustedPrimitives::IsOutsideEnclave(input, input_len) || 
    !crypto_blkcipher_type::tmp_output_len::TrustedPrimitives::IsOutsideEnclave(m_len, sizeof(uint64_t))) {
  crypto_blkcipher_type::tmp_output_len::TrustedPrimitives::BestEffortAbort ( "ecall_restore: input/output found to not be in untrusted memory." ) ;
  }
  int result = 0;
  size_t tmp_output_len;
  try {
    result = crypto_blkcipher_type::Restore(input, static_cast< size_t>(input_len) , i32,
                    &tmp_output_len);
  } catch (...) {
    LOG(FATAL) << "Uncaught exception in enclave";
  }
  if (m_len) {
    *m_len = static_cast< uint64_t> (tmp_output_len) ;
  }
  return result;
}

