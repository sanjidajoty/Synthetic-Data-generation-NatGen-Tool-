int fpm_log_write(char *sg) /* {{{ */ {
  char *s, *maxval;
  char buffer[FPM_LOG_BUFFER + 1];
  int token, suffix_len;
  size_t len, len2;
  struct fpm_scoreboard_proc_s proc, *notification;
  struct fpm_scoreboard_s *scoreboard;
  char tmp[129];
  char prev[129];
  time_t vector;
#ifdef HAVE_TIMES clock_t tms_total;
#endif if (!sg && (!prchind || tmp == -1)) { return -1; }
  if (!sg) {
    sg = prchind;
    suffix_len = 0;
  } else {
    suffix_len = 1;
  }
  vector = time(NULL);
  if (!suffix_len) {
    scoreboard = fpm_scoreboard_get();
    if (!scoreboard) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    notification = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!notification) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          scoreboard->pool);
      return -1;
    }
    proc = *notification;
    fpm_scoreboard_proc_release(notification);
  }
  token = 0;
  memset(buffer, '\0', sizeof(buffer));
  maxval = buffer;
  len = 0;
  s = sg;
  while (*s != '\0') { /* Test is we have place for 1 more char. */
    if (len >= FPM_LOG_BUFFER) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      len = FPM_LOG_BUFFER;
      break;
    }
    if (!token && *s == '%') {
      token = 1;
      memset(prev, '\0', sizeof(prev)); /* reset format */
      s++;
      continue;
    }
    if (token) {
      token = 0;
      len2 = 0;
      switch (*s) {
      case '%': /* '%' */
        *maxval = '%';
        len2 = 1;
        break;
#ifdef HAVE_TIMES case 'C': /* %CPU */
        if (prev[0] == '\0' || !strcasecmp(prev, "total")) {
          if (!suffix_len) {
            tms_total = proc.x.tms_utime + proc.x.den + proc.x.tms_cutime +
                        proc.x.nb_sections;
          }
        } else if (!strcasecmp(prev, "user")) {
          if (!suffix_len) {
            tms_total = proc.x.tms_utime + proc.x.tms_cutime;
          }
        } else if (!strcasecmp(prev, "system")) {
          if (!suffix_len) {
            tms_total = proc.x.den + proc.x.nb_sections;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *s, prev);
          return -1;
        }
        prev[0] = '\0';
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%.2f",
                          tms_total / fpm_scoreboard_get_tick() /
                              (proc.cpu_duration.tv_sec +
                               proc.cpu_duration.tv_usec / 1000000.) *
                              100.);
        }
        break;
#endif case 'd': /* duration µs */ /* seconds */
        if (prev[0] == '\0' || !strcasecmp(prev, "seconds")) {
          if (!suffix_len) {
            len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%.3f",
                            proc.duration.tv_sec +
                                proc.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(prev, "miliseconds") ||
                   !strcasecmp(prev, "mili")) {
          if (!suffix_len) {
            len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%.3f",
                            proc.duration.tv_sec * 1000. +
                                proc.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(prev, "microseconds") ||
                   !strcasecmp(prev, "micro")) {
          if (!suffix_len) {
            len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%lu",
                            proc.duration.tv_sec * 1000000UL +
                                proc.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *s, prev);
          return -1;
        }
        prev[0] = '\0';
        break;
      case 'e': /* fastcgi env  */
        if (prev[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *s);
          return -1;
        }
        if (!suffix_len) {
          char *expr = fcgi_getenv((fcgi_request *)SG(server_context), prev,
                                   strlen(prev));
          len2 =
              snprintf(maxval, FPM_LOG_BUFFER - len, "%s", expr ? expr : "-");
        }
        prev[0] = '\0';
        break;
      case 'f': /* script */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s",
                          *proc.script_filename ? proc.script_filename : "-");
        }
        break;
      case 'l': /* content length */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%zu",
                          proc.content_length);
        }
        break;
      case 'm': /* method */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s",
                          *proc.request_method ? proc.request_method : "-");
        }
        break;
      case 'M': /* memory */ /* seconds */
        if (prev[0] == '\0' || !strcasecmp(prev, "bytes")) {
          if (!suffix_len) {
            len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%zu", proc.memory);
          } /* kilobytes */
        } else if (!strcasecmp(prev, "kilobytes") ||
                   !strcasecmp(prev, "kilo")) {
          if (!suffix_len) {
            len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%lu",
                            proc.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(prev, "megabytes") ||
                   !strcasecmp(prev, "mega")) {
          if (!suffix_len) {
            len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%lu",
                            proc.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *s, prev);
          return -1;
        }
        prev[0] = '\0';
        break;
      case 'n': /* pool name */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s",
                          scoreboard->pool[0] ? scoreboard->pool : "-");
        }
        break;
      case 'o': /* header output  */
        if (prev[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *s);
          return -1;
        }
        if (!suffix_len) {
          sapi_header_struct *h;
          zend_llist_position pos;
          sapi_headers_struct *sapi_headers = &SG(sapi_headers);
          size_t quantum = strlen(prev);
          h = (sapi_header_struct *)zend_llist_get_first_ex(
              &sapi_headers->headers, &pos);
          while (h) {
            char *param;
            if (!h->header_len) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pos);
              continue;
            }
            if (!strstr(h->param, prev)) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pos);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (h->header_len <= quantum + 2) {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pos);
              continue;
            }
            if (h->param[quantum] != ':' || h->param[quantum + 1] != ' ') {
              h = (sapi_header_struct *)zend_llist_get_next_ex(
                  &sapi_headers->headers, &pos);
              continue;
            }
            param = h->param + quantum + 2;
            len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s",
                            param && *param ? param : "-"); /* found, done */
            break;
          }
          if (!len2) {
            len2 = 1;
            *maxval = '-';
          }
        }
        prev[0] = '\0';
        break;
      case 'p': /* PID */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%ld", (long)getpid());
        }
        break;
      case 'P': /* PID */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%ld", (long)getppid());
        }
        break;
      case 'q': /* query_string */
        if (!suffix_len) {
          len2 =
              snprintf(maxval, FPM_LOG_BUFFER - len, "%s", proc.query_string);
        }
        break;
      case 'Q': /* '?' */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s",
                          *proc.query_string ? "?" : "");
        }
        break;
      case 'r': /* request URI */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s", proc.request_uri);
        }
        break;
      case 'R': /* remote IP address */
        if (!suffix_len) {
          const char *tmp = fcgi_get_last_client_ip();
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s", tmp ? tmp : "-");
        }
        break;
      case 's': /* status */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%d",
                          SG(sapi_headers).http_response_code);
        }
        break;
      case 'T':
      case 't': /* time */
        if (!suffix_len) {
          time_t *t;
          if (*s == 't') {
            t = &proc.r;
          } else {
            t = &vector;
          }
          if (prev[0] == '\0') {
            strftime(tmp, sizeof(tmp) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(t));
          } else {
            strftime(tmp, sizeof(tmp) - 1, prev, localtime(t));
          }
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s", tmp);
        }
        prev[0] = '\0';
        break;
      case 'u': /* remote user */
        if (!suffix_len) {
          len2 = snprintf(maxval, FPM_LOG_BUFFER - len, "%s", proc.auth_user);
        }
        break;
      case '{': /* complex var */
        token = 1;
        {
          char *start;
          size_t trx0;
          start = ++s;
          while (*s != '\0') {
            if (*s == '}') {
              trx0 = s - start;
              if (trx0 >= sizeof(prev) - 1) {
                trx0 = sizeof(prev) - 1;
              }
              memcpy(prev, start, trx0);
              prev[trx0] = '\0';
              break;
            }
            s++;
          }
          if (s[1] == '\0') {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)", *s);
        return -1;
      }
      if (*s != '}' && prev[0] != '\0') {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *s);
        return -1;
      }
      s++;
      if (!suffix_len) {
        maxval += len2;
        len += len2;
      }
      if (len >= FPM_LOG_BUFFER) {
        zlog(ZLOG_NOTICE,
             "the log buffer is full (%d). The access log request has been "
             "truncated.",
             FPM_LOG_BUFFER);
        len = FPM_LOG_BUFFER;
        break;
      }
      continue;
    }
    if (!suffix_len) { // push the normal char to the output buffer * maxval = *
                       // s ; maxval ++ ; len ++ ; } s ++ ; } if ( ! suffix_len
                       // && strlen ( buffer ) > 0 ) { buffer [ len ] = '\n' ;
                       // write ( tmp , buffer , len + 1 ) ; } return 0 ; }