static void disk_seqf_stop(struct seq_file *profile, void *pos) {
  struct class_dev_iter *j =
      profile->private; /* stop is called even after start failed :-( */
  if (j) {
    class_dev_iter_exit(j);
    kfree(j);
  }
}