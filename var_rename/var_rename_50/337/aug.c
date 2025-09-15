int fpm_log_write(char *log_format) /* {{{ */ {
  char *csum, *entries;
  char buffer[FPM_LOG_BUFFER + 1];
  int table_id, start;
  size_t len, len2;
  struct fpm_scoreboard_proc_s proc, *success;
  struct fpm_scoreboard_s *self;
  char tmp[129];
  char blue[129];
  time_t signature;
#ifdef HAVE_TIMES clock_t b;
#endif if (!log_format && (!fpm_log_format || fpm_log_fd == -1)) {
    return -1;
  }
  if (!log_format) {
    log_format = fpm_log_format;
    start = 0;
  } else {
    start = 1;
  }
  signature = time(NULL);
  if (!start) {
    self = fpm_scoreboard_get();
    if (!self) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    success = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!success) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          self->pool);
      return -1;
    }
    proc = *success;
    fpm_scoreboard_proc_release(success);
  }
  table_id = 0;
  memset(buffer, '\0', sizeof(buffer));
  entries = buffer;
  len = 0;
  csum = log_format;
  while (*csum != '\0') { /* Test is we have place for 1 more char. */
    if (len >= FPM_LOG_BUFFER) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      len = FPM_LOG_BUFFER;
      break;
    }
    if (!table_id && *csum == '%') {
      table_id = 1;
      memset(blue, '\0', sizeof(blue)); /* reset format */
      csum++;
      continue;
    }
    if (table_id) {
      table_id = 0;
      len2 = 0;
      switch (*csum) {
      case '%': /* '%' */
        *entries = '%';
        len2 = 1;
        break;
#ifdef HAVE_TIMES case 'C': /* %CPU */
        if (blue[0] == '\0' || !strcasecmp(blue, "total")) {
          if (!start) {
            b = proc.last_request_cpu.passwd +
                proc.last_request_cpu.sin_family +
                proc.last_request_cpu.tms_cutime + proc.last_request_cpu.dummy;
          }
        } else if (!strcasecmp(blue, "user")) {
          if (!start) {
            b = proc.last_request_cpu.passwd + proc.last_request_cpu.tms_cutime;
          }
        } else if (!strcasecmp(blue, "system")) {
          if (!start) {
            b = proc.last_request_cpu.sin_family + proc.last_request_cpu.dummy;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *csum, blue);
          return -1;
        }
        blue[0] = '\0';
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%.2f",
                          b / fpm_scoreboard_get_tick() /
                              (proc.cpu_duration.tv_sec +
                               proc.cpu_duration.tv_usec / 1000000.) *
                              100.);
        }
        break;
#endif case 'd': /* duration µs */ /* seconds */
        if (blue[0] == '\0' || !strcasecmp(blue, "seconds")) {
          if (!start) {
            len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%.3f",
                            proc.duration.tv_sec +
                                proc.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(blue, "miliseconds") ||
                   !strcasecmp(blue, "mili")) {
          if (!start) {
            len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%.3f",
                            proc.duration.tv_sec * 1000. +
                                proc.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(blue, "microseconds") ||
                   !strcasecmp(blue, "micro")) {
          if (!start) {
            len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%lu",
                            proc.duration.tv_sec * 1000000UL +
                                proc.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *csum, blue);
          return -1;
        }
        blue[0] = '\0';
        break;
      case 'e': /* fastcgi env  */
        if (blue[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *csum);
          return -1;
        }
        if (!start) {
          char *env = fcgi_getenv((fcgi_request *)SG(server_context), blue,
                                  strlen(blue));
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s", env ? env : "-");
        }
        blue[0] = '\0';
        break;
      case 'f': /* script */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s",
                          *proc.script_filename ? proc.script_filename : "-");
        }
        break;
      case 'l': /* content length */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%zu",
                          proc.content_length);
        }
        break;
      case 'm': /* method */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s",
                          *proc.request_method ? proc.request_method : "-");
        }
        break;
      case 'M': /* memory */ /* seconds */
        if (blue[0] == '\0' || !strcasecmp(blue, "bytes")) {
          if (!start) {
            len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%zu", proc.memory);
          } /* kilobytes */
        } else if (!strcasecmp(blue, "kilobytes") ||
                   !strcasecmp(blue, "kilo")) {
          if (!start) {
            len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%lu",
                            proc.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(blue, "megabytes") ||
                   !strcasecmp(blue, "mega")) {
          if (!start) {
            len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%lu",
                            proc.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *csum, blue);
          return -1;
        }
        blue[0] = '\0';
        break;
      case 'n': /* pool name */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s",
                          self->pool[0] ? self->pool : "-");
        }
        break;
      case 'o': /* header output  */
        if (blue[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *csum);
          return -1;
        }
        if (!start) {
          sapi_header_struct *h;
          zend_llist_position pdev;
          sapi_headers_struct *sapi_headers = &SG(sapi_headers);
          size_t format_len = strlen(blue);
          h = (sapi_header_struct *)zend_llist_get_first_ex(
              &sapi_headers->headers, &pdev);
          while (h) {
            char *sdb_parent;
            if (!h->header_len) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pdev);
              continue;
            }
            if (!strstr(h->sdb_parent, blue)) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pdev);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (h->header_len <= format_len + 2) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pdev);
              continue;
            }
            if (h->sdb_parent[format_len] != ':' ||
                h->sdb_parent[format_len + 1] != ' ') {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pdev);
              continue;
            }
            sdb_parent = h->sdb_parent + format_len + 2;
            len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s",
                            sdb_parent && *sdb_parent ? sdb_parent
                                                      : "-"); /* found, done */
            break;
          }
          if (!len2) {
            len2 = 1;
            *entries = '-';
          }
        }
        blue[0] = '\0';
        break;
      case 'p': /* PID */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%ld", (long)getpid());
        }
        break;
      case 'P': /* PID */
        if (!start) {
          len2 =
              snprintf(entries, FPM_LOG_BUFFER - len, "%ld", (long)getppid());
        }
        break;
      case 'q': /* query_string */
        if (!start) {
          len2 =
              snprintf(entries, FPM_LOG_BUFFER - len, "%s", proc.query_string);
        }
        break;
      case 'Q': /* '?' */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s",
                          *proc.query_string ? "?" : "");
        }
        break;
      case 'r': /* request URI */
        if (!start) {
          len2 =
              snprintf(entries, FPM_LOG_BUFFER - len, "%s", proc.request_uri);
        }
        break;
      case 'R': /* remote IP address */
        if (!start) {
          const char *tmp = fcgi_get_last_client_ip();
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s", tmp ? tmp : "-");
        }
        break;
      case 's': /* status */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%d",
                          SG(sapi_headers).http_response_code);
        }
        break;
      case 'T':
      case 't': /* time */
        if (!start) {
          time_t *psd_info;
          if (*csum == 't') {
            psd_info = &proc.accepted_epoch;
          } else {
            psd_info = &signature;
          }
          if (blue[0] == '\0') {
            strftime(tmp, sizeof(tmp) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(psd_info));
          } else {
            strftime(tmp, sizeof(tmp) - 1, blue, localtime(psd_info));
          }
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s", tmp);
        }
        blue[0] = '\0';
        break;
      case 'u': /* remote user */
        if (!start) {
          len2 = snprintf(entries, FPM_LOG_BUFFER - len, "%s", proc.auth_user);
        }
        break;
      case '{': /* complex var */
        table_id = 1;
        {
          char *start;
          size_t bp;
          start = ++csum;
          while (*csum != '\0') {
            if (*csum == '}') {
              bp = csum - start;
              if (bp >= sizeof(blue) - 1) {
                bp = sizeof(blue) - 1;
              }
              memcpy(blue, start, bp);
              blue[bp] = '\0';
              break;
            }
            csum++;
          }
          if (csum[1] == '\0') {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)", *csum);
        return -1;
      }
      if (*csum != '}' && blue[0] != '\0') {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *csum);
        return -1;
      }
      csum++;
      if (!start) {
        entries += len2;
        len += len2;
      }
      continue;
    }
    if (!start) { // push the normal char to the output buffer * entries = *
                  // csum ; entries ++ ; len ++ ; } csum ++ ; } if ( ! start &&
                  // strlen ( buffer ) > 0 ) { buffer [ len ] = '\n' ; write (
                  // fpm_log_fd , buffer , len + 1 ) ; } return 0 ; }