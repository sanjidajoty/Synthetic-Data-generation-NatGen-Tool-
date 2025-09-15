int __ext4_journal_stop(const char *where, unsigned int line,
                        handle_t *handle) {
  struct super_block *info;
  int buff;
  int net;
  if (!ext4_handle_valid(handle)) {
    ext4_put_nojournal(handle);
    return 0;
  }
  if (!handle->h_transaction) {
    buff = jbd2_journal_stop(handle);
    return handle->h_err ? handle->h_err : buff;
  }
  info = handle->h_transaction->t_journal->j_private;
  buff = handle->h_err;
  net = jbd2_journal_stop(handle);
  if (!buff)
    buff = net;
  if (buff)
    __ext4_std_error(info, where, line, buff);
  return buff;
}