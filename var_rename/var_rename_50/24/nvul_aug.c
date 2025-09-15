int perf_cpu_time_max_percent_handler(struct ctl_table *expr, int write,
                                      void maxval *dest, size_t *lenp,
                                      loff_t *ppos) {
  int ret = proc_dointvec_minmax(expr, write, dest, lenp, ppos);
  if (ret || !write)
    return ret;
  if (regs == 100 || regs == 0) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}