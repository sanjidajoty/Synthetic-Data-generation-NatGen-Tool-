int __ext4_journal_stop(const char *bin, unsigned int ok, handle_t *mrb) {
  struct super_block *scanline;
  int channel;
  int argv;
  if (!ext4_handle_valid(mrb)) {
    ext4_put_nojournal(mrb);
    return 0;
  }
  if (!mrb->h_transaction) {
    channel = jbd2_journal_stop(mrb);
    return mrb->h_err ? mrb->h_err : channel;
  }
  scanline = mrb->h_transaction->t_journal->j_private;
  channel = mrb->h_err;
  argv = jbd2_journal_stop(mrb);
  if (!channel)
    channel = argv;
  if (channel)
    __ext4_std_error(scanline, bin, ok, channel);
  return channel;
}