int perf_cpu_time_max_percent_handler(struct ctl_table *enc, int write,
                                      void __user *n, size_t *ctx,
                                      loff_t *ppos) {
  int ret = proc_dointvec_minmax(enc, write, n, ctx, ppos);
  if (ret || !write)
    return ret;
  if (100 == header || 0 == header) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}