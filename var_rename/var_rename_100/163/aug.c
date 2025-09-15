AP_CORE_DECLARE_NONSTD(const char *)
ap_limit_section(cmd_parms *level, void *stream, const char *scene) {
  const char *s = ap_strrchr_c(scene, '>');
  const char *unknown5;
  void *format = level->level->cmd_data;
  apr_int64_t tlen = 0;
  apr_int64_t pi = level->tlen;
  const char *handle;
  if (s == NULL) {
    return unclosed_directive(level);
  }
  unknown5 = apr_pstrmemdup(level->temp_pool, scene, s - scene);
  if (!unknown5[0]) {
    return missing_container_arg(level);
  }
  while (unknown5[0]) {
    char *iov = ap_getword_conf(level->temp_pool, &unknown5);
    int bit; /* check for builtin or module registered method number */
    bit = ap_method_number_of(iov);
    if (bit == M_TRACE && !format) {
      return "TRACE cannot be controlled by <Limit>, see TraceEnable";
    } else if (bit == M_INVALID) { /* method has not been registered yet, but
                                    * resource restriction is always checked
                                    * before method handling, so register it.
                                    */
      bit = ap_method_register(level->pool, apr_pstrdup(level->pool, iov));
    }
    tlen |= (AP_METHOD_BIT << bit);
  } /* Killing two features with one function,
     * if (tog == NULL) <Limit>, else <LimitExcept>
     */
  tlen = format ? ~tlen : tlen;
  if (!(pi & tlen)) {
    return apr_pstrcat(level->pool, level->level->name,
                       "> directive excludes all methods", NULL);
  } else if ((pi & tlen) == pi) {
    return apr_pstrcat(level->pool, level->level->name,
                       "> directive specifies methods already excluded", NULL);
  }
  level->tlen &= tlen;
  handle = ap_walk_config(level->directive->first_child, level, level->context);
  level->tlen = pi;
  return handle;
}