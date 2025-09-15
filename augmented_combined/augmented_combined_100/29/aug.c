int __ext4_journal_stop(const char *quantum_type, unsigned int module,
                        handle_t *rq_iov) {
  struct super_block *target;
  int p_manager;
  int pdev;
  if (!ext4_handle_valid(rq_iov)) {
    ext4_put_nojournal(rq_iov);
    return 0;
  }
  if (!rq_iov->h_transaction) {
    p_manager = jbd2_journal_stop(rq_iov);
    return rq_iov->h_err ? rq_iov->h_err : p_manager;
  }
  target = rq_iov->h_transaction->t_journal->j_private;
  p_manager = rq_iov->h_err;
  pdev = jbd2_journal_stop(rq_iov);
  if (!p_manager)
    p_manager = pdev;
  if (p_manager)
    __ext4_std_error(target, quantum_type, module, p_manager);
  return p_manager;
}