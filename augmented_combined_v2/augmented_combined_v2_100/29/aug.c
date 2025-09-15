int __ext4_journal_stop(const char *is_tsimplejson, unsigned int ht,
                        handle_t *t) {
  struct super_block *size;
  int errno;
  int objects;
  if (!ext4_handle_valid(t)) {
    ext4_put_nojournal(t);
    return 0;
  }
  if (!t->h_transaction) {
    errno = jbd2_journal_stop(t);
    return t->h_err ? t->h_err : errno;
  }
  size = t->h_transaction->t_journal->j_private;
  errno = t->h_err;
  objects = jbd2_journal_stop(t);
  if (!errno)
    errno = objects;
  if (errno)
    __ext4_std_error(size, is_tsimplejson, ht, errno);
  return errno;
}