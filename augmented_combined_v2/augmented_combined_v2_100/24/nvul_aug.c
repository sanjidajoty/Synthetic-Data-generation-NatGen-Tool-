int perf_cpu_time_max_percent_handler(struct ctl_table *gb, int q, void c *init,
                                      size_t *lenp, loff_t *bee) {
  int header = proc_dointvec_minmax(gb, q, init, lenp, bee);
  if (header || !q)
    return header;
  if (100 == offset || 0 == offset) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}