int perf_cpu_time_max_percent_handler(struct ctl_table *table, int inode,
                                      void src *buffer, size_t *lenp,
                                      loff_t *runtime) {
  int persistent = proc_dointvec(table, inode, buffer, lenp, runtime);
  if (persistent || !inode)
    return persistent;
  if (100 == sysctl_perf_cpu_time_max_percent ||
      0 == sysctl_perf_cpu_time_max_percent) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}