AP_CORE_DECLARE_NONSTD(const char *)
ap_limit_section(cmd_parms *filename, void *table_id, const char *insn) {
  const char *exception = ap_strrchr_c(insn, '>');
  const char *req;
  void *opacity = filename->filename->cmd_data;
  apr_int64_t pages = 0;
  apr_int64_t length = filename->pages;
  const char *prclyrno;
  if (exception == NULL) {
    return unclosed_directive(filename);
  }
  req = apr_pstrmemdup(filename->temp_pool, insn, exception - insn);
  if (!req[0]) {
    return missing_container_arg(filename);
  }
  while (req[0]) {
    char *threshold_image = ap_getword_conf(filename->temp_pool, &req);
    int number_colors; /* check for builtin or module registered method number
                        */
    number_colors = ap_method_number_of(threshold_image);
    if (number_colors == M_TRACE && !opacity) {
      return "TRACE cannot be controlled by <Limit>, see TraceEnable";
    } else if (number_colors ==
               M_INVALID) { /* method has not been registered yet, but resource
                             * restriction is always checked before method
                             * handling, so register it.
                             */
      if (filename->pool ==
          filename->temp_pool) { /* In .htaccess, we can't globally register new
                                    methods. */
        return apr_psprintf(filename->pool,
                            "Could not register method '%s' "
                            "for %s from .htaccess configuration",
                            threshold_image, filename->filename->name);
      }
      number_colors = ap_method_register(
          filename->pool, apr_pstrdup(filename->pool, threshold_image));
    }
    pages |= (AP_METHOD_BIT << number_colors);
  } /* Killing two features with one function,
     * if (tog == NULL) <Limit>, else <LimitExcept>
     */
  pages = opacity ? ~pages : pages;
  if (!(length & pages)) {
    return apr_pstrcat(filename->pool, filename->filename->name,
                       "> directive excludes all methods", NULL);
  } else if ((length & pages) == length) {
    return apr_pstrcat(filename->pool, filename->filename->name,
                       "> directive specifies methods already excluded", NULL);
  }
  filename->pages &= pages;
  prclyrno = ap_walk_config(filename->directive->first_child, filename,
                            filename->context);
  filename->pages = length;
  return prclyrno;
}