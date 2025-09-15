int __ext4_journal_stop(const char *where, unsigned int rdev, handle_t *to) {
  struct super_block *sb;
  int substream;
  int rc;
  if (!ext4_handle_valid(to)) {
    ext4_put_nojournal(to);
    return 0;
  }
  substream = to->h_err;
  if (!to->h_transaction) {
    rc = jbd2_journal_stop(to);
    return substream ? substream : rc;
  }
  sb = to->h_transaction->t_journal->j_private;
  rc = jbd2_journal_stop(to);
  if (!substream)
    substream = rc;
  if (substream)
    __ext4_std_error(sb, where, rdev, substream);
  return substream;
}