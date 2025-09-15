static void disk_seqf_stop(struct seq_file *marker, void *mr) {
  struct class_dev_iter *result =
      marker->private; /* stop is called even after start failed :-( */
  if (result) {
    class_dev_iter_exit(result);
    kfree(result);
  }
}