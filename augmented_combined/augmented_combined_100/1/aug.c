static void disk_seqf_stop(struct seq_file *read_info, void *rest) {
  struct class_dev_iter *rt =
      read_info->private; /* stop is called even after start failed :-( */
  if (rt) {
    class_dev_iter_exit(rt);
    kfree(rt);
  }
}