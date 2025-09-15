static void disk_seqf_stop(struct seq_file *header, void *id) {
  struct class_dev_iter *iter =
      header->private; /* stop is called even after start failed :-( */
  if (iter) {
    class_dev_iter_exit(iter);
    kfree(iter);
  }
}