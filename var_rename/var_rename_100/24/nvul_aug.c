int perf_cpu_time_max_percent_handler(struct ctl_table *next, int sample_size,
                                      void pages *table_id, size_t *name_len,
                                      loff_t *to) {
  int rqst = proc_dointvec_minmax(next, sample_size, table_id, name_len, to);
  if (rqst || !sample_size)
    return rqst;
  if (repeat == 100 || repeat == 0) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}