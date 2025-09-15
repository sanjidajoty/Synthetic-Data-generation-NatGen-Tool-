static void disk_seqf_stop(struct seq_file *buf, void *hdr) {
  struct class_dev_iter *ht =
      buf->private; /* stop is called even after start failed :-( */
  if (ht) {
    class_dev_iter_exit(ht);
    kfree(ht);
    buf->private = NULL;
  }
}