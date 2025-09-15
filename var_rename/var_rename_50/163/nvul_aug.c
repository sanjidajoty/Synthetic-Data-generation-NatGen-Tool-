AP_CORE_DECLARE_NONSTD(const char *)
ap_limit_section(cmd_parms *packet_size, void *a, const char *arg) {
  const char *parameters = ap_strrchr_c(arg, '>');
  const char *limited_methods;
  void *substream = packet_size->packet_size->cmd_data;
  apr_int64_t timestamp = 0;
  apr_int64_t old_limited = packet_size->timestamp;
  const char *input;
  if (parameters == NULL) {
    return unclosed_directive(packet_size);
  }
  limited_methods =
      apr_pstrmemdup(packet_size->temp_pool, arg, parameters - arg);
  if (!limited_methods[0]) {
    return missing_container_arg(packet_size);
  }
  while (limited_methods[0]) {
    char *method = ap_getword_conf(packet_size->temp_pool, &limited_methods);
    int methnum; /* check for builtin or module registered method number */
    methnum = ap_method_number_of(method);
    if (methnum == M_TRACE && !substream) {
      return "TRACE cannot be controlled by <Limit>, see TraceEnable";
    } else if (methnum ==
               M_INVALID) { /* method has not been registered yet, but resource
                             * restriction is always checked before method
                             * handling, so register it.
                             */
      if (packet_size->pool ==
          packet_size->temp_pool) { /* In .htaccess, we can't globally register
                                       new methods. */
        return apr_psprintf(packet_size->pool,
                            "Could not register method '%s' "
                            "for %s from .htaccess configuration",
                            method, packet_size->packet_size->name);
      }
      methnum = ap_method_register(packet_size->pool,
                                   apr_pstrdup(packet_size->pool, method));
    }
    timestamp |= (AP_METHOD_BIT << methnum);
  } /* Killing two features with one function,
     * if (tog == NULL) <Limit>, else <LimitExcept>
     */
  timestamp = substream ? ~timestamp : timestamp;
  if (!(old_limited & timestamp)) {
    return apr_pstrcat(packet_size->pool, packet_size->packet_size->name,
                       "> directive excludes all methods", NULL);
  } else if ((old_limited & timestamp) == old_limited) {
    return apr_pstrcat(packet_size->pool, packet_size->packet_size->name,
                       "> directive specifies methods already excluded", NULL);
  }
  packet_size->timestamp &= timestamp;
  input = ap_walk_config(packet_size->directive->first_child, packet_size,
                         packet_size->context);
  packet_size->timestamp = old_limited;
  return input;
}