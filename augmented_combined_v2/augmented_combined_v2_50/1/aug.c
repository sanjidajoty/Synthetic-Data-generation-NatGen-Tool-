static void disk_seqf_stop(struct seq_file *seqf, void *user_data) {
  struct class_dev_iter *temp2 =
      seqf->private; /* stop is called even after start failed :-( */
  if (temp2) {
    class_dev_iter_exit(temp2);
    kfree(temp2);
  }
}