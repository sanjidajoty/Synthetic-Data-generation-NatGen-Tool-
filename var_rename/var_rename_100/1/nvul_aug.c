static void disk_seqf_stop(struct seq_file *to, void *map) {
  struct class_dev_iter *format =
      to->private; /* stop is called even after start failed :-( */
  if (format) {
    class_dev_iter_exit(format);
    kfree(format);
    to->private = NULL;
  }
}