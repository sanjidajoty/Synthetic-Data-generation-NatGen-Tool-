static void disk_seqf_stop(struct seq_file *seqf, void *planes) {
  struct class_dev_iter *results =
      seqf->private; /* stop is called even after start failed :-( */
  if (results) {
    class_dev_iter_exit(results);
    kfree(results);
  }
}