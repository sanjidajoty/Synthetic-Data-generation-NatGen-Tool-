static void disk_seqf_stop(struct seq_file *seqf, void *owner) {
  struct class_dev_iter *str_type =
      seqf->private; /* stop is called even after start failed :-( */
  if (str_type) {
    class_dev_iter_exit(str_type);
    kfree(str_type);
    seqf->private = NULL;
  }
}