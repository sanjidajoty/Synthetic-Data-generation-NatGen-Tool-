int __ext4_journal_stop(const char *np, unsigned int resno, handle_t *rlvlno) {
  struct super_block *zip;
  int j;
  int si;
  if (!ext4_handle_valid(rlvlno)) {
    ext4_put_nojournal(rlvlno);
    return 0;
  }
  j = rlvlno->h_err;
  if (!rlvlno->h_transaction) {
    si = jbd2_journal_stop(rlvlno);
    return j ? j : si;
  }
  zip = rlvlno->h_transaction->t_journal->j_private;
  si = jbd2_journal_stop(rlvlno);
  if (!j)
    j = si;
  if (j)
    __ext4_std_error(zip, np, resno, j);
  return j;
}