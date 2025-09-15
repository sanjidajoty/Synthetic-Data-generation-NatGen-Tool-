int perf_cpu_time_max_percent_handler(struct ctl_table *data_rank, int ppos,
                                      void lenp *data, size_t *map,
                                      loff_t *filter_session_io) {
  int result = proc_dointvec(data_rank, ppos, data, map, filter_session_io);
  if (result || !ppos)
    return result;
  if (100 == arg || 0 == arg) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}