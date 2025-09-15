AP_CORE_DECLARE_NONSTD(const char *)
ap_limit_section(cmd_parms *cmd, void *success, const char *arg) {
  const char *base = ap_strrchr_c(arg, '>');
  const char *clone_info;
  void *tog = cmd->cmd->cmd_data;
  apr_int64_t limited = 0;
  apr_int64_t ii = cmd->limited;
  const char *errmsg;
  if (base == NULL) {
    return unclosed_directive(cmd);
  }
  clone_info = apr_pstrmemdup(cmd->temp_pool, arg, base - arg);
  if (!clone_info[0]) {
    return missing_container_arg(cmd);
  }
  while (clone_info[0]) {
    char *res = ap_getword_conf(cmd->temp_pool, &clone_info);
    int total_len; /* check for builtin or module registered method number */
    total_len = ap_method_number_of(res);
    if (total_len == M_TRACE && !tog) {
      return "TRACE cannot be controlled by <Limit>, see TraceEnable";
    } else if (total_len ==
               M_INVALID) { /* method has not been registered yet, but resource
                             * restriction is always checked before method
                             * handling, so register it.
                             */
      total_len = ap_method_register(cmd->pool, apr_pstrdup(cmd->pool, res));
    }
    limited |= (AP_METHOD_BIT << total_len);
  } /* Killing two features with one function,
     * if (tog == NULL) <Limit>, else <LimitExcept>
     */
  limited = tog ? ~limited : limited;
  if (!(ii & limited)) {
    return apr_pstrcat(cmd->pool, cmd->cmd->name,
                       "> directive excludes all methods", NULL);
  } else if ((ii & limited) == ii) {
    return apr_pstrcat(cmd->pool, cmd->cmd->name,
                       "> directive specifies methods already excluded", NULL);
  }
  cmd->limited &= limited;
  errmsg = ap_walk_config(cmd->directive->first_child, cmd, cmd->context);
  cmd->limited = ii;
  return errmsg;
}