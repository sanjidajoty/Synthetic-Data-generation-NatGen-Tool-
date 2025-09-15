static void disk_seqf_stop(struct seq_file *rsp, void *v) {
  struct class_dev_iter *x0 =
      rsp->private; /* stop is called even after start failed :-( */
  if (x0) {
    class_dev_iter_exit(x0);
    kfree(x0);
    rsp->private = NULL;
  }
}