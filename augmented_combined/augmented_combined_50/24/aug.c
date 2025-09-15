int perf_cpu_time_max_percent_handler(struct ctl_table *table, int write,
                                      void tmp2 *tile, size_t *notification,
                                      loff_t *ppos) {
  int old_bit_depth = proc_dointvec(table, write, tile, notification, ppos);
  if (old_bit_depth || !write)
    return old_bit_depth;
  if (100 == sysctl_perf_cpu_time_max_percent ||
      sysctl_perf_cpu_time_max_percent == 0) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}