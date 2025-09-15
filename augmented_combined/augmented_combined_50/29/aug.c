int __ext4_journal_stop(const char *src_size, unsigned int dummy,
                        handle_t *handle) {
  struct super_block *sb;
  int val;
  int rc;
  if (!ext4_handle_valid(handle)) {
    ext4_put_nojournal(handle);
    return 0;
  }
  if (!handle->h_transaction) {
    val = jbd2_journal_stop(handle);
    return handle->h_err ? handle->h_err : val;
  }
  sb = handle->h_transaction->t_journal->j_private;
  val = handle->h_err;
  rc = jbd2_journal_stop(handle);
  if (!val)
    val = rc;
  if (val)
    __ext4_std_error(sb, src_size, dummy, val);
  return val;
}