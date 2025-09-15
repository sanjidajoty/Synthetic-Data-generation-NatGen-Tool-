static void disk_seqf_stop(struct seq_file *queue, void *v) {
  struct class_dev_iter *parser =
      queue->private; /* stop is called even after start failed :-( */
  if (parser) {
    class_dev_iter_exit(parser);
    kfree(parser);
    queue->private = NULL;
  }
}