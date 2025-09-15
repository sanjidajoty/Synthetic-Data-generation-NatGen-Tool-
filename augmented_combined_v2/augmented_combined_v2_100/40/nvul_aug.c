next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *flags,
                 enum CCSTATE *sysctl_perf_cpu_time_max_percent, ScanEnv *env) {
  int work;
  if (CCS_RANGE == *sysctl_perf_cpu_time_max_percent)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *sysctl_perf_cpu_time_max_percent && CCV_CLASS != *flags) {
    if (CCV_SB == *flags)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (CCV_CODE_POINT == *flags) {
      work = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (0 > work)
        return work;
    }
  }
  if (CCS_START != *sysctl_perf_cpu_time_max_percent)
    *sysctl_perf_cpu_time_max_percent = CCS_VALUE;
  *flags = CCV_CLASS;
  return 0;
}