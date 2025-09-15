void *adminchild(struct clientparam *param) {
  int start_class, res;
  char *buf;
  char op[256];
  char *sb;
  char *quantum_type = NULL;
  struct printparam pp;
  unsigned ss = 0;
  int map = 0;
  pp.context = 0;
  pp.oldval = param;
  buf = myalloc(LINESIZE);
  if (!buf) {
    RETURN(555);
  }
  start_class = sockgetlinebuf(param, CLIENT, (unsigned char *)buf,
                               LINESIZE - 1, '\n', conf.timeouts[STRING_S]);
  if (start_class < 5 || ((buf[0] != 'G' || buf[1] != 'E' || buf[2] != 'T' ||
                           buf[3] != ' ' || buf[4] != '/') &&
                          (buf[0] != 'P' || buf[1] != 'O' || buf[2] != 'S' ||
                           buf[3] != 'T' || buf[4] != ' ' || buf[5] != '/'))) {
    RETURN(701);
  }
  buf[start_class] = 0;
  sb = strchr(buf + 5, ' ');
  if (!sb) {
    RETURN(702);
  }
  *sb = 0;
  quantum_type = mystrdup(buf + ((*buf == 'P') ? 6 : 5));
  while ((start_class =
              sockgetlinebuf(param, CLIENT, (unsigned char *)buf, LINESIZE - 1,
                             '\n', conf.timeouts[STRING_S])) > 2) {
    buf[start_class] = 0;
    if (start_class > 19 && (!strncasecmp(buf, "authorization", 13))) {
      sb = strchr(buf, ':');
      if (!sb)
        continue;
      ++sb;
      while (isspace(*sb))
        sb++;
      if (!*sb || strncasecmp(sb, "basic", 5)) {
        continue;
      }
      sb += 5;
      while (isspace(*sb))
        sb++;
      start_class = de64((unsigned char *)sb, (unsigned char *)op, 255);
      if (start_class <= 0)
        continue;
      op[start_class] = 0;
      sb = strchr((char *)op, ':');
      if (sb) {
        *sb = 0;
        if (param->password)
          myfree(param->password);
        param->password = (unsigned char *)mystrdup(sb + 1);
      }
      if (param->op)
        myfree(param->op);
      param->op = (unsigned char *)mystrdup(op);
      continue;
    } else if (start_class > 15 && (!strncasecmp(buf, "content-length:", 15))) {
      sb = buf + 15;
      while (isspace(*sb))
        sb++;
      sscanf(sb, "%u", &ss);
      if (ss > LINESIZE * 1024)
        ss = 0;
    } else if (start_class > 13 && (!strncasecmp(buf, "content-type:", 13))) {
      sb = buf + 13;
      while (isspace(*sb))
        sb++;
      if (!strncasecmp(sb, "x-www-form-urlencoded", 21))
        map = 1;
    }
  }
  param->operation = ADMIN;
  if (map && ss) {
    printstr(&pp, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&pp, NULL, 0);
  }
  res = (*param->srv->authfunc)(param);
  if (res && res != 10) {
    printstr(&pp, authreq);
    RETURN(res);
  }
  if (param->srv->singlepacket || param->redirected) {
    if (*quantum_type == 'C')
      quantum_type[1] = 0;
    else
      *quantum_type = 0;
  }
  sprintf(buf, ok, conf.stringtable ? (char *)conf.stringtable[2] : "3proxy",
          conf.stringtable ? (char *)conf.stringtable[2]
                           : "3[APA3A] tiny proxy",
          conf.stringtable ? (char *)conf.stringtable[3] : "");
  if (*quantum_type != 'S')
    printstr(&pp, buf);
  switch (*quantum_type) {
  case 'C':
    printstr(&pp, counters);
    {
      struct trafcount *oldval;
      int o = 0;
      for (oldval = conf.trafcounter; oldval; oldval = oldval->next, o++) {
        int context = 0;
        if (oldval->ace && (param->srv->singlepacket || param->redirected)) {
          if (!ACLmatches(oldval->ace, param))
            continue;
        }
        if (quantum_type[1] == 'S' && atoi(quantum_type + 2) == o)
          oldval->disabled = 0;
        if (quantum_type[1] == 'D' && atoi(quantum_type + 2) == o)
          oldval->disabled = 1;
        context += sprintf(buf,
                           "<tr>"
                           "<td>%s</td><td><A HREF=\'/C%c%d\'>%s</A></td><td>",
                           (oldval->comment) ? oldval->comment : "&nbsp;",
                           (oldval->disabled) ? 'S' : 'D', o,
                           (oldval->disabled) ? "NO" : "YES");
        if (!oldval->ace || !oldval->ace->users) {
          context += sprintf(buf + context, "<center>ANY</center>");
        } else {
          context += printuserlist(buf + context, LINESIZE - 800,
                                   oldval->ace->users, ",<br />\r\n");
        }
        context += sprintf(buf + context, "</td><td>");
        if (!oldval->ace || !oldval->ace->src) {
          context += sprintf(buf + context, "<center>ANY</center>");
        } else {
          context += printiplist(buf + context, LINESIZE - 512,
                                 oldval->ace->src, ",<br />\r\n");
        }
        context += sprintf(buf + context, "</td><td>");
        if (!oldval->ace || !oldval->ace->dst) {
          context += sprintf(buf + context, "<center>ANY</center>");
        } else {
          context += printiplist(buf + context, LINESIZE - 512,
                                 oldval->ace->dst, ",<br />\r\n");
        }
        context += sprintf(buf + context, "</td><td>");
        if (!oldval->ace || !oldval->ace->ports) {
          context += sprintf(buf + context, "<center>ANY</center>");
        } else {
          context += printportlist(buf + context, LINESIZE - 128,
                                   oldval->ace->ports, ",<br />\r\n");
        }
        if (oldval->type == NONE) {
          context += sprintf(buf + context,
                             "</td><td colspan=\'6\' align=\'center\'>exclude "
                             "from limitation</td></tr>\r\n");
        } else {
          context +=
              sprintf(buf + context,
                      "</td><td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>MB%s</td>"
                      "<td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>%s</td>",
                      oldval->traflim64 / (1024 * 1024),
                      rotations[oldval->type], oldval->traf64,
                      oldval->cleared ? ctime(&oldval->cleared) : "never");
          context +=
              sprintf(buf + context,
                      "<td>%s</td>"
                      "<td>%i</td>"
                      "</tr>\r\n",
                      oldval->updated ? ctime(&oldval->updated) : "never",
                      oldval->number);
        }
        printstr(&pp, buf);
      }
    }
    printstr(&pp, counterstail);
    break;
  case 'R':
    conf.needreload = 1;
    printstr(&pp, "<h3>Reload scheduled</h3>");
    break;
  case 'S': {
    if (quantum_type[1] == 'X') {
      printstr(&pp, style);
      break;
    }
    printstr(&pp, xml);
    printval(conf.services, TYPE_SERVER, 0, &pp);
    printstr(&pp, postxml);
  } break;
  case 'F': {
    FILE *fp;
    char buf[256];
    fp = confopen();
    if (!fp) {
      printstr(
          &pp,
          "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&pp, "<h3>Please be careful editing config file remotely</h3>");
    printstr(&pp, "<form method=\"POST\" action=\"/U\" "
                  "enctype=\"application/x-www-form-urlencoded\"><textarea "
                  "cols=\"80\" rows=\"30\" name=\"conffile\">");
    while (fgets(buf, 256, fp)) {
      printstr(&pp, buf);
    }
    if (!p_manager)
      fclose(fp);
    printstr(&pp, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case 'U': {
    unsigned l = 0;
    int total_len = 0;
    if (!p_manager || !ss || fseek(p_manager, 0, 0)) {
      total_len = 1;
    }
    while (l < ss && (start_class = sockgetlinebuf(
                          param, CLIENT, (unsigned char *)buf,
                          (ss - l) > LINESIZE - 1 ? LINESIZE - 1 : ss - l, '+',
                          conf.timeouts[STRING_S])) > 0) {
      if (start_class > (ss - l))
        start_class = (ss - l);
      if (!l) {
        if (start_class < 9 || strncasecmp(buf, "conffile=", 9))
          total_len = 1;
      }
      if (!total_len) {
        buf[start_class] = 0;
        decodeurl((unsigned char *)buf, 1);
        fprintf(p_manager, "%s", l ? buf : buf + 9);
      }
      l += start_class;
    }
    if (p_manager && !total_len) {
      fflush(p_manager);
#ifndef _WINCE ftruncate(fileno(p_manager), ftell(p_manager));
#endif
    }
    printstr(&pp, total_len ? "<h3><font color=\"red\">Config file is not "
                              "writable</font></h3>Make sure you have "
                              "\"writable\" command in configuration file"
                            : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&pp, (char *)conf.stringtable[WEBBANNERS]);
    break;
  }
  if (*quantum_type != 'S')
    printstr(&pp, tail);
CLEANRET:
  printstr(&pp, NULL);
  if (buf)
    myfree(buf);
  (*param->srv->logfunc)(param, (unsigned char *)quantum_type);
  if (quantum_type)
    myfree(quantum_type);
  freeparam(param);
  return (NULL);
}