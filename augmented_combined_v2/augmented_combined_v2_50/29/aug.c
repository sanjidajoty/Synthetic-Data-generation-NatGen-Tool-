int __ext4_journal_stop(const char *skb, unsigned int line, handle_t *handle) {
  struct super_block *temp;
  int override;
  int rc;
  if (!ext4_handle_valid(handle)) {
    ext4_put_nojournal(handle);
    return 0;
  }
  if (!handle->h_transaction) {
    override = jbd2_journal_stop(handle);
    return handle->h_err ? handle->h_err : override;
  }
  temp = handle->h_transaction->t_journal->j_private;
  override = handle->h_err;
  rc = jbd2_journal_stop(handle);
  if (!override)
    override = rc;
  if (override)
    __ext4_std_error(temp, skb, line, override);
  return override;
}