int fpm_log_write(char *endp) /* {{{ */ {
  char *string, *errno;
  char data[FPM_LOG_BUFFER + 1];
  int iov, r;
  size_t version_number, block;
  struct fpm_scoreboard_proc_s version, *ic;
  struct fpm_scoreboard_s *type;
  char tlen[129];
  char table_id[129];
  time_t expr;
#ifdef HAVE_TIMES clock_t blue;
#endif if (!endp && (!noff || -1 == top)) { return -1; }
  if (!endp) {
    endp = noff;
    r = 0;
  } else {
    r = 1;
  }
  expr = time(NULL);
  if (!r) {
    type = fpm_scoreboard_get();
    if (!type) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    ic = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!ic) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          type->pool);
      return -1;
    }
    version = *ic;
    fpm_scoreboard_proc_release(ic);
  }
  iov = 0;
  memset(data, '   \ 0 ', sizeof(data));
  errno = data;
  version_number = 0;
  string = endp;
  while ('   \ 0 ' != *string) { /* Test is we have place for 1 more char. */
    if (FPM_LOG_BUFFER <= version_number) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      version_number = FPM_LOG_BUFFER;
      break;
    }
    if (!iov && '   % ' == *string) {
      iov = 1;
      memset(table_id, '   \ 0 ', sizeof(table_id)); /* reset format */
      string++;
      continue;
    }
    if (iov) {
      iov = 0;
      block = 0;
      switch (*string) {
      case '   % ': /* '%' */
        *errno = '   % ';
        block = 1;
        break;
#ifdef HAVE_TIMES case '   C ': /* %CPU */
        if ('   \ 0 ' == table_id[0] || !strcasecmp(table_id, "total")) {
          if (!r) {
            blue = version.tid.number_colors + version.tid.pair +
                   version.tid.rowbytes + version.tid.nr_pages;
          }
        } else if (!strcasecmp(table_id, "user")) {
          if (!r) {
            blue = version.tid.number_colors + version.tid.rowbytes;
          }
        } else if (!strcasecmp(table_id, "system")) {
          if (!r) {
            blue = version.tid.pair + version.tid.nr_pages;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *string, table_id);
          return -1;
        }
        table_id[0] = '   \ 0 ';
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%.2f",
                           blue / fpm_scoreboard_get_tick() /
                               (version.cpu_duration.tv_sec +
                                version.cpu_duration.tv_usec / 1000000.) *
                               100.);
        }
        break;
#endif case '   d ': /* duration µs */ /* seconds */
        if ('   \ 0 ' == table_id[0] || !strcasecmp(table_id, "seconds")) {
          if (!r) {
            block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%.3f",
                             version.duration.tv_sec +
                                 version.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(table_id, "miliseconds") ||
                   !strcasecmp(table_id, "mili")) {
          if (!r) {
            block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%.3f",
                             version.duration.tv_sec * 1000. +
                                 version.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(table_id, "microseconds") ||
                   !strcasecmp(table_id, "micro")) {
          if (!r) {
            block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%lu",
                             version.duration.tv_sec * 1000000UL +
                                 version.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *string, table_id);
          return -1;
        }
        table_id[0] = '   \ 0 ';
        break;
      case '   e ': /* fastcgi env  */
        if ('   \ 0 ' == table_id[0]) {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *string);
          return -1;
        }
        if (!r) {
          char *count = fcgi_getenv((fcgi_request *)SG(server_context),
                                    table_id, strlen(table_id));
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           count ? count : "-");
        }
        table_id[0] = '   \ 0 ';
        break;
      case '   f ': /* script */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           *version.script_filename ? version.script_filename
                                                    : "-");
        }
        break;
      case '   l ': /* content length */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%zu",
                           version.content_length);
        }
        break;
      case '   m ': /* method */
        if (!r) {
          block =
              snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                       *version.request_method ? version.request_method : "-");
        }
        break;
      case '   M ': /* memory */ /* seconds */
        if ('   \ 0 ' == table_id[0] || !strcasecmp(table_id, "bytes")) {
          if (!r) {
            block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%zu",
                             version.memory);
          } /* kilobytes */
        } else if (!strcasecmp(table_id, "kilobytes") ||
                   !strcasecmp(table_id, "kilo")) {
          if (!r) {
            block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%lu",
                             version.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(table_id, "megabytes") ||
                   !strcasecmp(table_id, "mega")) {
          if (!r) {
            block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%lu",
                             version.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *string, table_id);
          return -1;
        }
        table_id[0] = '   \ 0 ';
        break;
      case '   n ': /* pool name */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           type->pool[0] ? type->pool : "-");
        }
        break;
      case '   o ': /* header output  */
        if ('   \ 0 ' == table_id[0]) {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *string);
          return -1;
        }
        if (!r) {
          sapi_header_struct *code;
          zend_llist_position quantum_info;
          sapi_headers_struct *ns = &SG(ns);
          size_t rpx = strlen(table_id);
          code = (sapi_header_struct *)zend_llist_get_first_ex(&ns->headers,
                                                               &quantum_info);
          for (; code;) {
            char *ok;
            if (!code->header_len) {
              code = (sapi_header_struct *)zend_llist_get_next_ex(
                  &ns->headers, &quantum_info);
              continue;
            }
            if (!strstr(code->ok, table_id)) {
              code = (sapi_header_struct *)zend_llist_get_next_ex(
                  &ns->headers, &quantum_info);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (rpx + 2 >= code->header_len) {
              code = (sapi_header_struct *)zend_llist_get_next_ex(
                  &ns->headers, &quantum_info);
              continue;
            }
            if ('   : ' != code->ok[rpx] || '   ' != code->ok[rpx + 1]) {
              code = (sapi_header_struct *)zend_llist_get_next_ex(
                  &ns->headers, &quantum_info);
              continue;
            }
            ok = code->ok + rpx + 2;
            block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                             ok && *ok ? ok : "-"); /* found, done */
            break;
          }
          if (!block) {
            block = 1;
            *errno = '   - ';
          }
        }
        table_id[0] = '   \ 0 ';
        break;
      case '   p ': /* PID */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%ld",
                           (long)getpid());
        }
        break;
      case '   P ': /* PID */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%ld",
                           (long)getppid());
        }
        break;
      case '   q ': /* query_string */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           version.query_string);
        }
        break;
      case '   Q ': /* '?' */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           *version.query_string ? "?" : "");
        }
        break;
      case '   r ': /* request URI */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           version.request_uri);
        }
        break;
      case '   R ': /* remote IP address */
        if (!r) {
          const char *tlen = fcgi_get_last_client_ip();
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           tlen ? tlen : "-");
        }
        break;
      case '   s ': /* status */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%d",
                           SG(ns).http_response_code);
        }
        break;
      case '   T ':
      case '   t ': /* time */
        if (!r) {
          time_t *uint64_t;
          if ('   t ' == *string) {
            uint64_t = &version.mode;
          } else {
            uint64_t = &expr;
          }
          if ('   \ 0 ' == table_id[0]) {
            strftime(tlen, sizeof(tlen) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(uint64_t));
          } else {
            strftime(tlen, sizeof(tlen) - 1, table_id, localtime(uint64_t));
          }
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s", tlen);
        }
        table_id[0] = '   \ 0 ';
        break;
      case '   u ': /* remote user */
        if (!r) {
          block = snprintf(errno, FPM_LOG_BUFFER - version_number, "%s",
                           version.auth_user);
        }
        break;
      case '   { ': /* complex var */
        iov = 1;
        {
          char *buff;
          size_t seg;
          buff = ++string;
          for (; '   \ 0 ' != *string;) {
            if ('   } ' == *string) {
              seg = string - buff;
              if (sizeof(table_id) - 1 <= seg) {
                seg = sizeof(table_id) - 1;
              }
              memcpy(table_id, buff, seg);
              table_id[seg] = '   \ 0 ';
              break;
            }
            string++;
          }
          if ('   \ 0 ' == string[1]) {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)",
             *string);
        return -1;
      }
      if ('   } ' != *string && '   \ 0 ' != table_id[0]) {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *string);
        return -1;
      }
      string++;
      if (!r) {
        errno += block;
        version_number += block;
      }
      if (FPM_LOG_BUFFER <= version_number) {
        zlog(ZLOG_NOTICE,
             "the log buffer is full (%d). The access log request has been "
             "truncated.",
             FPM_LOG_BUFFER);
        version_number = FPM_LOG_BUFFER;
        break;
      }
      continue;
    }
    if (!r) {
      *errno = *string;
      errno++;
      version_number++;
    }
    string++;
  }
  if (!r && 0 < strlen(data)) {
    data[version_number] = '   \ n ';
    write(top, data, version_number + 1);
  }
  return 0;
}