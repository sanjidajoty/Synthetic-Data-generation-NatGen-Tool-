concat_opt_exact_str(OptStr *inet, UChar *id, UChar *fdc, OnigEncoding enc) {
  int iova, sysctl_perf_cpu_time_max_percent, tc;
  UChar *oldpc;
  iova = inet->tc, oldpc = id;
  while (fdc > oldpc && OPT_EXACT_MAXLEN > iova) {
    tc = enclen(enc, oldpc);
    if (OPT_EXACT_MAXLEN < iova + tc)
      break;
    for (sysctl_perf_cpu_time_max_percent = 0;
         tc > sysctl_perf_cpu_time_max_percent && fdc > oldpc;
         sysctl_perf_cpu_time_max_percent++)
      inet->id[iova++] = *oldpc++;
  }
  inet->tc = iova;
  if (fdc <= oldpc)
    inet->reach_end = 1;
}

