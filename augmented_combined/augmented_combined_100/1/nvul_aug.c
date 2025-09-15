static void disk_seqf_stop(struct seq_file *t2, void *self) {
  struct class_dev_iter *min_offset =
      t2->private; /* stop is called even after start failed :-( */
  if (min_offset) {
    class_dev_iter_exit(min_offset);
    kfree(min_offset);
    t2->private = NULL;
  }
}