int fpm_log_write(char *log_format) /* {{{ */ {
  char *pages, *dest;
  char vstart[FPM_LOG_BUFFER + 1];
  int token, test;
  size_t len, len2;
  struct fpm_scoreboard_proc_s proc, *buf_len;
  struct fpm_scoreboard_s *scoreboard;
  char tmp[129];
  char total_len[129];
  time_t now_epoch;
#ifdef HAVE_TIMES clock_t arg;
#endif if (!log_format && (!from || -1 == cid)) { return -1; }
  if (!log_format) {
    log_format = from;
    test = 0;
  } else {
    test = 1;
  }
  now_epoch = time(NULL);
  if (!test) {
    scoreboard = fpm_scoreboard_get();
    if (!scoreboard) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    buf_len = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!buf_len) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          scoreboard->pool);
      return -1;
    }
    proc = *buf_len;
    fpm_scoreboard_proc_release(buf_len);
  }
  token = 0;
  memset(vstart, '   \ 0 ', sizeof(vstart));
  dest = vstart;
  len = 0;
  pages = log_format;
  while ('   \ 0 ' != *pages) { /* Test is we have place for 1 more char. */
    if (FPM_LOG_BUFFER <= len) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      len = FPM_LOG_BUFFER;
      break;
    }
    if (!token && '   % ' == *pages) {
      token = 1;
      memset(total_len, '   \ 0 ', sizeof(total_len)); /* reset format */
      pages++;
      continue;
    }
    if (token) {
      token = 0;
      len2 = 0;
      switch (*pages) {
      case '   % ': /* '%' */
        *dest = '   % ';
        len2 = 1;
        break;
#ifdef HAVE_TIMES case '   C ': /* %CPU */
        if (total_len[0] == '   \ 0 ' || !strcasecmp(total_len, "total")) {
          if (!test) {
            arg = proc.last_request_cpu.tms_utime + proc.last_request_cpu.res +
                  proc.last_request_cpu.tms_cutime +
                  proc.last_request_cpu.tms_cstime;
          }
        } else if (!strcasecmp(total_len, "user")) {
          if (!test) {
            arg = proc.last_request_cpu.tms_utime +
                  proc.last_request_cpu.tms_cutime;
          }
        } else if (!strcasecmp(total_len, "system")) {
          if (!test) {
            arg = proc.last_request_cpu.res + proc.last_request_cpu.tms_cstime;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *pages, total_len);
          return -1;
        }
        total_len[0] = '   \ 0 ';
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%.2f",
                          arg / fpm_scoreboard_get_tick() /
                              (proc.cpu_duration.tv_sec +
                               proc.cpu_duration.tv_usec / 1000000.) *
                              100.);
        }
        break;
#endif case '   d ': /* duration µs */ /* seconds */
        if (total_len[0] == '   \ 0 ' || !strcasecmp(total_len, "seconds")) {
          if (!test) {
            len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%.3f",
                            proc.duration.tv_sec +
                                proc.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(total_len, "miliseconds") ||
                   !strcasecmp(total_len, "mili")) {
          if (!test) {
            len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%.3f",
                            proc.duration.tv_sec * 1000. +
                                proc.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(total_len, "microseconds") ||
                   !strcasecmp(total_len, "micro")) {
          if (!test) {
            len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%lu",
                            proc.duration.tv_sec * 1000000UL +
                                proc.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *pages, total_len);
          return -1;
        }
        total_len[0] = '   \ 0 ';
        break;
      case '   e ': /* fastcgi env  */
        if ('   \ 0 ' == total_len[0]) {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *pages);
          return -1;
        }
        if (!test) {
          char *env = fcgi_getenv((fcgi_request *)SG(server_context), total_len,
                                  strlen(total_len));
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s", env ? env : "-");
        }
        total_len[0] = '   \ 0 ';
        break;
      case '   f ': /* script */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s",
                          *proc.script_filename ? proc.script_filename : "-");
        }
        break;
      case '   l ': /* content length */
        if (!test) {
          len2 =
              snprintf(dest, FPM_LOG_BUFFER - len, "%zu", proc.content_length);
        }
        break;
      case '   m ': /* method */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s",
                          *proc.request_method ? proc.request_method : "-");
        }
        break;
      case '   M ': /* memory */ /* seconds */
        if (total_len[0] == '   \ 0 ' || !strcasecmp(total_len, "bytes")) {
          if (!test) {
            len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%zu", proc.memory);
          } /* kilobytes */
        } else if (!strcasecmp(total_len, "kilobytes") ||
                   !strcasecmp(total_len, "kilo")) {
          if (!test) {
            len2 =
                snprintf(dest, FPM_LOG_BUFFER - len, "%lu", proc.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(total_len, "megabytes") ||
                   !strcasecmp(total_len, "mega")) {
          if (!test) {
            len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%lu",
                            proc.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *pages, total_len);
          return -1;
        }
        total_len[0] = '   \ 0 ';
        break;
      case '   n ': /* pool name */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s",
                          scoreboard->pool[0] ? scoreboard->pool : "-");
        }
        break;
      case '   o ': /* header output  */
        if ('   \ 0 ' == total_len[0]) {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *pages);
          return -1;
        }
        if (!test) {
          sapi_header_struct *h;
          zend_llist_position pos;
          sapi_headers_struct *addr = &SG(addr);
          size_t zalloc = strlen(total_len);
          h = (sapi_header_struct *)zend_llist_get_first_ex(&addr->headers,
                                                            &pos);
          for (; h;) {
            char *sb;
            if (!h->header_len) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&addr->headers,
                                                               &pos);
              continue;
            }
            if (!strstr(h->sb, total_len)) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&addr->headers,
                                                               &pos);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (h->header_len <= zalloc + 2) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&addr->headers,
                                                               &pos);
              continue;
            }
            if (h->sb[zalloc] != '   : ' || h->sb[zalloc + 1] != '   ') {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&addr->headers,
                                                               &pos);
              continue;
            }
            sb = h->sb + zalloc + 2;
            len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s",
                            sb && *sb ? sb : "-"); /* found, done */
            break;
          }
          if (!len2) {
            len2 = 1;
            *dest = '   - ';
          }
        }
        total_len[0] = '   \ 0 ';
        break;
      case '   p ': /* PID */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%ld", (long)getpid());
        }
        break;
      case '   P ': /* PID */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%ld", (long)getppid());
        }
        break;
      case '   q ': /* query_string */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s", proc.query_string);
        }
        break;
      case '   Q ': /* '?' */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s",
                          *proc.query_string ? "?" : "");
        }
        break;
      case '   r ': /* request URI */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s", proc.request_uri);
        }
        break;
      case '   R ': /* remote IP address */
        if (!test) {
          const char *tmp = fcgi_get_last_client_ip();
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s", tmp ? tmp : "-");
        }
        break;
      case '   s ': /* status */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%d",
                          SG(addr).http_response_code);
        }
        break;
      case '   T ':
      case '   t ': /* time */
        if (!test) {
          time_t *sdb;
          if (*pages == '   t ') {
            sdb = &proc.m;
          } else {
            sdb = &now_epoch;
          }
          if (total_len[0] == '   \ 0 ') {
            strftime(tmp, sizeof(tmp) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(sdb));
          } else {
            strftime(tmp, sizeof(tmp) - 1, total_len, localtime(sdb));
          }
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s", tmp);
        }
        total_len[0] = '   \ 0 ';
        break;
      case '   u ': /* remote user */
        if (!test) {
          len2 = snprintf(dest, FPM_LOG_BUFFER - len, "%s", proc.auth_user);
        }
        break;
      case '   { ': /* complex var */
        token = 1;
        {
          char *src_size;
          size_t ref;
          src_size = ++pages;
          for (; '   \ 0 ' != *pages;) {
            if (*pages == '   } ') {
              ref = pages - src_size;
              if (ref >= sizeof(total_len) - 1) {
                ref = sizeof(total_len) - 1;
              }
              memcpy(total_len, src_size, ref);
              total_len[ref] = '   \ 0 ';
              break;
            }
            pages++;
          }
          if (pages[1] == '   \ 0 ') {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)", *pages);
        return -1;
      }
      if ('   } ' != *pages && '   \ 0 ' != total_len[0]) {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *pages);
        return -1;
      }
      pages++;
      if (!test) {
        dest += len2;
        len += len2;
      }
      if (FPM_LOG_BUFFER <= len) {
        zlog(ZLOG_NOTICE,
             "the log buffer is full (%d). The access log request has been "
             "truncated.",
             FPM_LOG_BUFFER);
        len = FPM_LOG_BUFFER;
        break;
      }
      continue;
    }
    if (!test) {
      *dest = *pages;
      dest++;
      len++;
    }
    pages++;
  }
  if (!test && 0 < strlen(vstart)) {
    vstart[len] = '   \ n ';
    write(cid, vstart, len + 1);
  }
  return 0;
}