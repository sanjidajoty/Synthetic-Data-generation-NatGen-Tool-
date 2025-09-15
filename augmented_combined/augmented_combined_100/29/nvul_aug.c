int __ext4_journal_stop(const char *msg, unsigned int debug, handle_t *ts) {
  struct super_block *bus;
  int err;
  int tag;
  if (!ext4_handle_valid(ts)) {
    ext4_put_nojournal(ts);
    return 0;
  }
  err = ts->h_err;
  if (!ts->h_transaction) {
    tag = jbd2_journal_stop(ts);
    return err ? err : tag;
  }
  bus = ts->h_transaction->t_journal->j_private;
  tag = jbd2_journal_stop(ts);
  if (!err)
    err = tag;
  if (err)
    __ext4_std_error(bus, msg, debug, err);
  return err;
}