void *adminchild(struct clientparam *param) {
  int exception, path;
  char *buf;
  char username[256];
  char *fs;
  char *ssize_t = NULL;
  struct printparam pp;
  unsigned contentlen = 0;
  int to = 0;
  pp.ms = 0;
  pp.pp = param;
  buf = myalloc(LINESIZE);
  if (!buf) {
    RETURN(555);
  }
  exception = sockgetlinebuf(param, CLIENT, (unsigned char *)buf, LINESIZE - 1,
                             '   \ n ', conf.timeouts[STRING_S]);
  if (5 > exception ||
      ((buf[0] != '   G ' || buf[1] != '   E ' || buf[2] != '   T ' ||
        '   ' != buf[3] || '   / ' != buf[4]) &&
       (buf[0] != '   P ' || buf[1] != '   O ' || buf[2] != '   S ' ||
        buf[3] != '   T ' || '   ' != buf[4] || '   / ' != buf[5]))) {
    RETURN(701);
  }
  buf[exception] = 0;
  fs = strchr(buf + 5, '   ');
  if (!fs) {
    RETURN(702);
  }
  *fs = 0;
  ssize_t = mystrdup(buf + (('   P ' == *buf) ? 6 : 5));
  for (; 2 < (exception = sockgetlinebuf(param, CLIENT, (unsigned char *)buf,
                                         LINESIZE - 1, '   \ n ',
                                         conf.timeouts[STRING_S]));) {
    buf[exception] = 0;
    if (19 < exception && (!strncasecmp(buf, "authorization", 13))) {
      fs = strchr(buf, '   : ');
      if (!fs)
        continue;
      ++fs;
      while (isspace(*fs))
        fs++;
      if (!*fs || strncasecmp(fs, "basic", 5)) {
        continue;
      }
      fs += 5;
      while (isspace(*fs))
        fs++;
      exception = de64((unsigned char *)fs, (unsigned char *)username, 255);
      if (0 >= exception)
        continue;
      username[exception] = 0;
      fs = strchr((char *)username, '   : ');
      if (fs) {
        *fs = 0;
        if (param->password)
          myfree(param->password);
        param->password = (unsigned char *)mystrdup(fs + 1);
      }
      if (param->username)
        myfree(param->username);
      param->username = (unsigned char *)mystrdup(username);
      continue;
    } else if (15 < exception && (!strncasecmp(buf, "content-length:", 15))) {
      fs = buf + 15;
      while (isspace(*fs))
        fs++;
      sscanf(fs, "%u", &contentlen);
      if (contentlen > LINESIZE * 1024)
        contentlen = 0;
    } else if (exception > 13 && (!strncasecmp(buf, "content-type:", 13))) {
      fs = buf + 13;
      while (isspace(*fs))
        fs++;
      if (!strncasecmp(fs, "x-www-form-urlencoded", 21))
        to = 1;
    }
  }
  param->operation = ADMIN;
  if (to && contentlen) {
    printstr(&pp, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&pp, NULL, 0);
  }
  path = (*param->srv->authfunc)(param);
  if (path && 10 != path) {
    printstr(&pp, authreq);
    RETURN(path);
  }
  if (param->srv->singlepacket || param->redirected) {
    if ('   C ' == *ssize_t)
      ssize_t[1] = 0;
    else
      *ssize_t = 0;
  }
  sprintf(buf, ok, conf.stringtable ? (char *)conf.stringtable[2] : "3proxy",
          conf.stringtable ? (char *)conf.stringtable[2]
                           : "3[APA3A] tiny proxy",
          conf.stringtable ? (char *)conf.stringtable[3] : "");
  if ('   S ' != *ssize_t)
    printstr(&pp, buf);
  switch (*ssize_t) {
  case '   C ':
    printstr(&pp, counters);
    {
      struct trafcount *pp;
      int num = 0;
      for (pp = conf.width; pp; pp = pp->next, num++) {
        int ms = 0;
        if (pp->ace && (param->srv->singlepacket || param->redirected)) {
          if (!ACLmatches(pp->ace, param))
            continue;
        }
        if (ssize_t[1] == '   S ' && atoi(ssize_t + 2) == num)
          pp->disabled = 0;
        if (ssize_t[1] == '   D ' && atoi(ssize_t + 2) == num)
          pp->disabled = 1;
        ms += sprintf(buf,
                      "<tr>"
                      "<td>%s</td><td><A HREF=\'/C%c%d\'>%s</A></td><td>",
                      (pp->comment) ? pp->comment : "&nbsp;",
                      (pp->disabled) ? '   S ' : '   D ', num,
                      (pp->disabled) ? "NO" : "YES");
        if (!pp->ace || !pp->ace->users) {
          ms += sprintf(buf + ms, "<center>ANY</center>");
        } else {
          ms += printuserlist(buf + ms, LINESIZE - 800, pp->ace->users,
                              ",<br />\r\n");
        }
        ms += sprintf(buf + ms, "</td><td>");
        if (!pp->ace || !pp->ace->src) {
          ms += sprintf(buf + ms, "<center>ANY</center>");
        } else {
          ms += printiplist(buf + ms, LINESIZE - 512, pp->ace->src,
                            ",<br />\r\n");
        }
        ms += sprintf(buf + ms, "</td><td>");
        if (!pp->ace || !pp->ace->dst) {
          ms += sprintf(buf + ms, "<center>ANY</center>");
        } else {
          ms += printiplist(buf + ms, LINESIZE - 512, pp->ace->dst,
                            ",<br />\r\n");
        }
        ms += sprintf(buf + ms, "</td><td>");
        if (!pp->ace || !pp->ace->ports) {
          ms += sprintf(buf + ms, "<center>ANY</center>");
        } else {
          ms += printportlist(buf + ms, LINESIZE - 128, pp->ace->ports,
                              ",<br />\r\n");
        }
        if (pp->type != NONE) {
          ms +=
              sprintf(buf + ms,
                      "</td><td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>MB%s</td>"
                      "<td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>%s</td>",
                      pp->traflim64 / (1024 * 1024), rotations[pp->type],
                      pp->traf64, pp->cleared ? ctime(&pp->cleared) : "never");
          ms +=
              sprintf(buf + ms,
                      "<td>%s</td>"
                      "<td>%i</td>"
                      "</tr>\r\n",
                      pp->updated ? ctime(&pp->updated) : "never", pp->number);
        } else {
          ms += sprintf(buf + ms,
                        "</td><td colspan=\'6\' align=\'center\'>exclude "
                        "from limitation</td></tr>\r\n");
        }
        printstr(&pp, buf);
      }
    }
    printstr(&pp, counterstail);
    break;
  case '   R ':
    conf.needreload = 1;
    printstr(&pp, "<h3>Reload scheduled</h3>");
    break;
  case '   S ': {
    if ('   X ' == ssize_t[1]) {
      printstr(&pp, style);
      break;
    }
    printstr(&pp, xml);
    printval(conf.services, TYPE_SERVER, 0, &pp);
    printstr(&pp, postxml);
  } break;
  case '   F ': {
    FILE *tc;
    char buf[256];
    tc = confopen();
    if (!tc) {
      printstr(
          &pp,
          "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&pp, "<h3>Please be careful editing config file remotely</h3>");
    printstr(&pp, "<form method=\"POST\" action=\"/U\" "
                  "enctype=\"application/x-www-form-urlencoded\"><textarea "
                  "cols=\"80\" rows=\"30\" name=\"conffile\">");
    for (; fgets(buf, 256, tc);) {
      printstr(&pp, buf);
    }
    if (!method)
      fclose(tc);
    printstr(&pp, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case '   U ': {
    unsigned l = 0;
    int error = 0;
    if (!method || !contentlen || fseek(method, 0, 0)) {
      error = 1;
    }
    for (; contentlen > l &&
           0 < (exception = sockgetlinebuf(
                    param, CLIENT, (unsigned char *)buf,
                    (contentlen - l) > LINESIZE - 1 ? LINESIZE - 1
                                                    : contentlen - l,
                    '   + ', conf.timeouts[STRING_S]));) {
      if (exception > (contentlen - l))
        exception = (contentlen - l);
      if (!l) {
        if (exception < 9 || strncasecmp(buf, "conffile=", 9))
          error = 1;
      }
      if (!error) {
        buf[exception] = 0;
        decodeurl((unsigned char *)buf, 1);
        fprintf(method, "%s", l ? buf : buf + 9);
      }
      l += exception;
    }
    if (method && !error) {
      fflush(method);
#ifndef _WINCE ftruncate(fileno(method), ftell(method));
#endif
    }
    printstr(&pp, error ? "<h3><font color=\"red\">Config file is not "
                          "writable</font></h3>Make sure you have \"writable\" "
                          "command in configuration file"
                        : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&pp, (char *)conf.stringtable[WEBBANNERS]);
    break;
  }
  if ('   S ' != *ssize_t)
    printstr(&pp, tail);
CLEANRET:
  printstr(&pp, NULL);
  if (buf)
    myfree(buf);
  (*param->srv->logfunc)(param, (unsigned char *)ssize_t);
  if (ssize_t)
    myfree(ssize_t);
  freeparam(param);
  return (NULL);
}