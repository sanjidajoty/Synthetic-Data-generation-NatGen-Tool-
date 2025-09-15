int fpm_log_write(char *log_format) /* {{{ */ {
  char *s, *mem;
  char buffer[FPM_LOG_BUFFER + 1];
  int prcvind, test;
  size_t unknown3, len2;
  struct fpm_scoreboard_proc_s proc, *read_info;
  struct fpm_scoreboard_s *prev;
  char col[129];
  char format[129];
  time_t now_epoch;
#ifdef HAVE_TIMES clock_t error;
#endif if (!log_format && (!fpm_log_format || -1 == green_primary)) {
    return -1;
  }
  if (!log_format) {
    log_format = fpm_log_format;
    test = 0;
  } else {
    test = 1;
  }
  now_epoch = time(NULL);
  if (!test) {
    prev = fpm_scoreboard_get();
    if (!prev) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    read_info = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!read_info) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          prev->pool);
      return -1;
    }
    proc = *read_info;
    fpm_scoreboard_proc_release(read_info);
  }
  prcvind = 0;
  memset(buffer, '   \ 0 ', sizeof(buffer));
  mem = buffer;
  unknown3 = 0;
  s = log_format;
  while ('   \ 0 ' != *s) { /* Test is we have place for 1 more char. */
    if (FPM_LOG_BUFFER <= unknown3) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      unknown3 = FPM_LOG_BUFFER;
      break;
    }
    if (!prcvind && '   % ' == *s) {
      prcvind = 1;
      memset(format, '   \ 0 ', sizeof(format)); /* reset format */
      s++;
      continue;
    }
    if (prcvind) {
      prcvind = 0;
      len2 = 0;
      switch (*s) {
      case '   % ': /* '%' */
        *mem = '   % ';
        len2 = 1;
        break;
#ifdef HAVE_TIMES case '   C ': /* %CPU */
        if (format[0] == '   \ 0 ' || !strcasecmp(format, "total")) {
          if (!test) {
            error = proc.rq_iov.tms_utime + proc.rq_iov.addr +
                    proc.rq_iov.avpkt + proc.rq_iov.ci;
          }
        } else if (!strcasecmp(format, "user")) {
          if (!test) {
            error = proc.rq_iov.tms_utime + proc.rq_iov.avpkt;
          }
        } else if (!strcasecmp(format, "system")) {
          if (!test) {
            error = proc.rq_iov.addr + proc.rq_iov.ci;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *s, format);
          return -1;
        }
        format[0] = '   \ 0 ';
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%.2f",
                          error / fpm_scoreboard_get_tick() /
                              (proc.cpu_duration.tv_sec +
                               proc.cpu_duration.tv_usec / 1000000.) *
                              100.);
        }
        break;
#endif case '   d ': /* duration µs */ /* seconds */
        if ('   \ 0 ' == format[0] || !strcasecmp(format, "seconds")) {
          if (!test) {
            len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%.3f",
                            proc.duration.tv_sec +
                                proc.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(format, "miliseconds") ||
                   !strcasecmp(format, "mili")) {
          if (!test) {
            len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%.3f",
                            proc.duration.tv_sec * 1000. +
                                proc.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(format, "microseconds") ||
                   !strcasecmp(format, "micro")) {
          if (!test) {
            len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%lu",
                            proc.duration.tv_sec * 1000000UL +
                                proc.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *s, format);
          return -1;
        }
        format[0] = '   \ 0 ';
        break;
      case '   e ': /* fastcgi env  */
        if ('   \ 0 ' == format[0]) {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *s);
          return -1;
        }
        if (!test) {
          char *env = fcgi_getenv((fcgi_request *)SG(server_context), format,
                                  strlen(format));
          len2 =
              snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s", env ? env : "-");
        }
        format[0] = '   \ 0 ';
        break;
      case '   f ': /* script */
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s",
                          *proc.script_filename ? proc.script_filename : "-");
        }
        break;
      case '   l ': /* content length */
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%zu",
                          proc.content_length);
        }
        break;
      case '   m ': /* method */
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s",
                          *proc.request_method ? proc.request_method : "-");
        }
        break;
      case '   M ': /* memory */ /* seconds */
        if (format[0] == '   \ 0 ' || !strcasecmp(format, "bytes")) {
          if (!test) {
            len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%zu", proc.memory);
          } /* kilobytes */
        } else if (!strcasecmp(format, "kilobytes") ||
                   !strcasecmp(format, "kilo")) {
          if (!test) {
            len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%lu",
                            proc.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(format, "megabytes") ||
                   !strcasecmp(format, "mega")) {
          if (!test) {
            len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%lu",
                            proc.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *s, format);
          return -1;
        }
        format[0] = '   \ 0 ';
        break;
      case '   n ': /* pool name */
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s",
                          prev->pool[0] ? prev->pool : "-");
        }
        break;
      case '   o ': /* header output  */
        if ('   \ 0 ' == format[0]) {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *s);
          return -1;
        }
        if (!test) {
          sapi_header_struct *h;
          zend_llist_position pos;
          sapi_headers_struct *endp = &SG(endp);
          size_t den = strlen(format);
          h = (sapi_header_struct *)zend_llist_get_first_ex(&endp->headers,
                                                            &pos);
          for (; h;) {
            char *header;
            if (!h->header_len) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&endp->headers,
                                                               &pos);
              continue;
            }
            if (!strstr(h->header, format)) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&endp->headers,
                                                               &pos);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (h->header_len <= den + 2) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&endp->headers,
                                                               &pos);
              continue;
            }
            if (h->header[den] != '   : ' || h->header[den + 1] != '   ') {
              h = (sapi_header_struct *)zend_llist_get_next_ex(&endp->headers,
                                                               &pos);
              continue;
            }
            header = h->header + den + 2;
            len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s",
                            header && *header ? header : "-"); /* found, done */
            break;
          }
          if (!len2) {
            len2 = 1;
            *mem = '   - ';
          }
        }
        format[0] = '   \ 0 ';
        break;
      case '   p ': /* PID */
        if (!test) {
          len2 =
              snprintf(mem, FPM_LOG_BUFFER - unknown3, "%ld", (long)getpid());
        }
        break;
      case '   P ': /* PID */
        if (!test) {
          len2 =
              snprintf(mem, FPM_LOG_BUFFER - unknown3, "%ld", (long)getppid());
        }
        break;
      case '   q ': /* query_string */
        if (!test) {
          len2 =
              snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s", proc.query_string);
        }
        break;
      case '   Q ': /* '?' */
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s",
                          *proc.query_string ? "?" : "");
        }
        break;
      case '   r ': /* request URI */
        if (!test) {
          len2 =
              snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s", proc.request_uri);
        }
        break;
      case '   R ': /* remote IP address */
        if (!test) {
          const char *col = fcgi_get_last_client_ip();
          len2 =
              snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s", col ? col : "-");
        }
        break;
      case '   s ': /* status */
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%d",
                          SG(endp).http_response_code);
        }
        break;
      case '   T ':
      case '   t ': /* time */
        if (!test) {
          time_t *t;
          if (*s == '   t ') {
            t = &proc.server;
          } else {
            t = &now_epoch;
          }
          if (format[0] == '   \ 0 ') {
            strftime(col, sizeof(col) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(t));
          } else {
            strftime(col, sizeof(col) - 1, format, localtime(t));
          }
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s", col);
        }
        format[0] = '   \ 0 ';
        break;
      case '   u ': /* remote user */
        if (!test) {
          len2 = snprintf(mem, FPM_LOG_BUFFER - unknown3, "%s", proc.auth_user);
        }
        break;
      case '   { ': /* complex var */
        prcvind = 1;
        {
          char *start;
          size_t number_colors;
          start = ++s;
          for (; '   \ 0 ' != *s;) {
            if (*s == '   } ') {
              number_colors = s - start;
              if (number_colors >= sizeof(format) - 1) {
                number_colors = sizeof(format) - 1;
              }
              memcpy(format, start, number_colors);
              format[number_colors] = '   \ 0 ';
              break;
            }
            s++;
          }
          if (s[1] == '   \ 0 ') {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)", *s);
        return -1;
      }
      if ('   } ' != *s && '   \ 0 ' != format[0]) {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *s);
        return -1;
      }
      s++;
      if (!test) {
        mem += len2;
        unknown3 += len2;
      }
      continue;
    }
    if (!test) {
      *mem = *s;
      mem++;
      unknown3++;
    }
    s++;
  }
  if (!test && 0 < strlen(buffer)) {
    buffer[unknown3] = '   \ n ';
    write(green_primary, buffer, unknown3 + 1);
  }
  return 0;
}