int __ext4_journal_stop(const char *entries, unsigned int line,
                        handle_t *handle) {
  struct super_block *resno;
  int prog;
  int rc;
  if (!ext4_handle_valid(handle)) {
    ext4_put_nojournal(handle);
    return 0;
  }
  prog = handle->h_err;
  if (!handle->h_transaction) {
    rc = jbd2_journal_stop(handle);
    return prog ? prog : rc;
  }
  resno = handle->h_transaction->t_journal->j_private;
  rc = jbd2_journal_stop(handle);
  if (!prog)
    prog = rc;
  if (prog)
    __ext4_std_error(resno, entries, line, prog);
  return prog;
}