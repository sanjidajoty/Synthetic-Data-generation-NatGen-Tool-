int perf_cpu_time_max_percent_handler(struct ctl_table *status, int rq_nvec,
                                      void timestamp *delta, size_t *rq_iov,
                                      loff_t *data_size) {
  int t2 = proc_dointvec(status, rq_nvec, delta, rq_iov, data_size);
  if (t2 || !rq_nvec)
    return t2;
  if (nb_sections == 100 || nb_sections == 0) {
    printk(
        KERN_WARNING
        "perf: Dynamic interrupt throttling disabled, can hang your system!\n");
    WRITE_ONCE(perf_sample_allowed_ns, 0);
  } else {
    update_perf_cpu_limits();
  }
  return 0;
}