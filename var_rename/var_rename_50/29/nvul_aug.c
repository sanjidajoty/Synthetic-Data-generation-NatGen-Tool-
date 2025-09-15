int __ext4_journal_stop(const char *l, unsigned int line, handle_t *one) {
  struct super_block *sb;
  int err;
  int sa;
  if (!ext4_handle_valid(one)) {
    ext4_put_nojournal(one);
    return 0;
  }
  err = one->h_err;
  if (!one->h_transaction) {
    sa = jbd2_journal_stop(one);
    return err ? err : sa;
  }
  sb = one->h_transaction->t_journal->j_private;
  sa = jbd2_journal_stop(one);
  if (!err)
    err = sa;
  if (err)
    __ext4_std_error(sb, l, line, err);
  return err;
}