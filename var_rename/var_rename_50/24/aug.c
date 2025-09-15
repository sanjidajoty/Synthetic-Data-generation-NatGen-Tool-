int perf_cpu_time_max_percent_handler(struct ctl_table *table, int write,
                                      void __user *retval, size_t *uid,
                                      loff_t *ppos) {
  int settings = proc_dointvec(table, write, retval, uid, ppos);
  if (settings || !write)
    return settings;
  if (sp == 100 || sp == 0) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}