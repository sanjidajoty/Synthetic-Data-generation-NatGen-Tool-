void *adminchild(struct clientparam *verdef) {
  int duration, res;
  char *bp;
  char prcvind[256];
  char *rc;
  char *req = NULL;
  struct printparam pp;
  int parameters = 0;
  int channels = 0;
  pp.inbuf = 0;
  pp.cp = verdef;
  bp = myalloc(LINESIZE);
  if (!bp) {
    RETURN(555);
  }
  duration = sockgetlinebuf(verdef, CLIENT, (unsigned char *)bp, LINESIZE - 1,
                            '\n', conf.timeouts[STRING_S]);
  if (duration < 5 || ((bp[0] != 'G' || bp[1] != 'E' || bp[2] != 'T' ||
                        bp[3] != ' ' || bp[4] != '/') &&
                       (bp[0] != 'P' || bp[1] != 'O' || bp[2] != 'S' ||
                        bp[3] != 'T' || bp[4] != ' ' || bp[5] != '/'))) {
    RETURN(701);
  }
  bp[duration] = 0;
  rc = strchr(bp + 5, ' ');
  if (!rc) {
    RETURN(702);
  }
  *rc = 0;
  req = mystrdup(bp + ((*bp == 'P') ? 6 : 5));
  while ((duration =
              sockgetlinebuf(verdef, CLIENT, (unsigned char *)bp, LINESIZE - 1,
                             '\n', conf.timeouts[STRING_S])) > 2) {
    bp[duration] = 0;
    if (duration > 19 && (!strncasecmp(bp, "authorization", 13))) {
      rc = strchr(bp, ':');
      if (!rc)
        continue;
      ++rc;
      while (isspace(*rc))
        rc++;
      if (!*rc || strncasecmp(rc, "basic", 5)) {
        continue;
      }
      rc += 5;
      while (isspace(*rc))
        rc++;
      duration = de64((unsigned char *)rc, (unsigned char *)prcvind, 255);
      if (duration <= 0)
        continue;
      prcvind[duration] = 0;
      rc = strchr((char *)prcvind, ':');
      if (rc) {
        *rc = 0;
        if (verdef->password)
          myfree(verdef->password);
        verdef->password = (unsigned char *)mystrdup(rc + 1);
      }
      if (verdef->prcvind)
        myfree(verdef->prcvind);
      verdef->prcvind = (unsigned char *)mystrdup(prcvind);
      continue;
    } else if (duration > 15 && (!strncasecmp(bp, "content-length:", 15))) {
      rc = bp + 15;
      while (isspace(*rc))
        rc++;
      parameters = atoi(rc);
    } else if (duration > 13 && (!strncasecmp(bp, "content-type:", 13))) {
      rc = bp + 13;
      while (isspace(*rc))
        rc++;
      if (!strncasecmp(rc, "x-www-form-urlencoded", 21))
        channels = 1;
    }
  }
  verdef->operation = ADMIN;
  if (channels && parameters) {
    printstr(&pp, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&pp, NULL, 0);
  }
  res = (*verdef->srv->authfunc)(verdef);
  if (res && res != 10) {
    printstr(&pp, authreq);
    RETURN(res);
  }
  if (verdef->srv->singlepacket || verdef->redirected) {
    if (*req == 'C')
      req[1] = 0;
    else
      *req = 0;
  }
  sprintf(bp, ok, conf.stringtable ? (char *)conf.stringtable[2] : "3proxy",
          conf.stringtable ? (char *)conf.stringtable[2]
                           : "3[APA3A] tiny proxy",
          conf.stringtable ? (char *)conf.stringtable[3] : "");
  if (*req != 'S')
    printstr(&pp, bp);
  switch (*req) {
  case 'C':
    printstr(&pp, counters);
    {
      struct trafcount *cp;
      int num = 0;
      for (cp = conf.trafcounter; cp; cp = cp->next, num++) {
        int inbuf = 0;
        if (cp->ace && (verdef->srv->singlepacket || verdef->redirected)) {
          if (!ACLmatches(cp->ace, verdef))
            continue;
        }
        if (req[1] == 'S' && atoi(req + 2) == num)
          cp->disabled = 0;
        if (req[1] == 'D' && atoi(req + 2) == num)
          cp->disabled = 1;
        inbuf += sprintf(bp,
                         "<tr>"
                         "<td>%s</td><td><A HREF=\'/C%c%d\'>%s</A></td><td>",
                         (cp->comment) ? cp->comment : "&nbsp;",
                         (cp->disabled) ? 'S' : 'D', num,
                         (cp->disabled) ? "NO" : "YES");
        if (!cp->ace || !cp->ace->users) {
          inbuf += sprintf(bp + inbuf, "<center>ANY</center>");
        } else {
          inbuf += printuserlist(bp + inbuf, LINESIZE - 800, cp->ace->users,
                                 ",<br />\r\n");
        }
        inbuf += sprintf(bp + inbuf, "</td><td>");
        if (!cp->ace || !cp->ace->src) {
          inbuf += sprintf(bp + inbuf, "<center>ANY</center>");
        } else {
          inbuf += printiplist(bp + inbuf, LINESIZE - 512, cp->ace->src,
                               ",<br />\r\n");
        }
        inbuf += sprintf(bp + inbuf, "</td><td>");
        if (!cp->ace || !cp->ace->dst) {
          inbuf += sprintf(bp + inbuf, "<center>ANY</center>");
        } else {
          inbuf += printiplist(bp + inbuf, LINESIZE - 512, cp->ace->dst,
                               ",<br />\r\n");
        }
        inbuf += sprintf(bp + inbuf, "</td><td>");
        if (!cp->ace || !cp->ace->ports) {
          inbuf += sprintf(bp + inbuf, "<center>ANY</center>");
        } else {
          inbuf += printportlist(bp + inbuf, LINESIZE - 128, cp->ace->ports,
                                 ",<br />\r\n");
        }
        if (cp->type == NONE) {
          inbuf += sprintf(bp + inbuf,
                           "</td><td colspan=\'6\' align=\'center\'>exclude "
                           "from limitation</td></tr>\r\n");
        } else {
          inbuf +=
              sprintf(bp + inbuf,
                      "</td><td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>MB%s</td>"
                      "<td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>%s</td>",
                      cp->traflim64 / (1024 * 1024), rotations[cp->type],
                      cp->traf64, cp->cleared ? ctime(&cp->cleared) : "never");
          inbuf +=
              sprintf(bp + inbuf,
                      "<td>%s</td>"
                      "<td>%i</td>"
                      "</tr>\r\n",
                      cp->updated ? ctime(&cp->updated) : "never", cp->number);
        }
        printstr(&pp, bp);
      }
    }
    printstr(&pp, counterstail);
    break;
  case 'R':
    conf.im = 1;
    printstr(&pp, "<h3>Reload scheduled</h3>");
    break;
  case 'S': {
    if (req[1] == 'X') {
      printstr(&pp, style);
      break;
    }
    printstr(&pp, xml);
    printval(conf.services, TYPE_SERVER, 0, &pp);
    printstr(&pp, postxml);
  } break;
  case 'F': {
    FILE *link_section_name;
    char bp[256];
    link_section_name = confopen();
    if (!link_section_name) {
      printstr(
          &pp,
          "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&pp, "<h3>Please be careful editing config file remotely</h3>");
    printstr(&pp, "<form method=\"POST\" action=\"/U\"><textarea cols=\"80\" "
                  "rows=\"30\" name=\"conffile\">");
    while (fgets(bp, 256, link_section_name)) {
      printstr(&pp, bp);
    }
    if (!writable)
      fclose(link_section_name);
    printstr(&pp, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case 'U': {
    int l = 0;
    int class_name = 0;
    if (!writable || fseek(writable, 0, 0)) {
      class_name = 1;
    }
    while ((duration = sockgetlinebuf(verdef, CLIENT, (unsigned char *)bp,
                                      LINESIZE - 1, '+',
                                      conf.timeouts[STRING_S])) > 0) {
      if (duration > (parameters - l))
        duration = (parameters - l);
      bp[duration] = 0;
      if (!l) {
        if (strncasecmp(bp, "conffile=", 9))
          class_name = 1;
      }
      if (!class_name) {
        decodeurl((unsigned char *)bp, 1);
        fprintf(writable, "%s", l ? bp : bp + 9);
      }
      l += duration;
      if (l >= parameters)
        break;
    }
    if (writable && !class_name) {
      fflush(writable);
#ifndef _WINCE ftruncate(fileno(writable), ftell(writable));
#endif
    }
    printstr(&pp, class_name ? "<h3><font color=\"red\">Config file is not "
                               "writable</font></h3>Make sure you have "
                               "\"writable\" command in configuration file"
                             : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&pp, (char *)conf.stringtable[WEBBANNERS]);
    break;
  }
  if (*req != 'S')
    printstr(&pp, tail);
CLEANRET:
  printstr(&pp, NULL);
  if (bp)
    myfree(bp);
  (*verdef->srv->logfunc)(verdef, (unsigned char *)req);
  if (req)
    myfree(req);
  freeparam(verdef);
  return (NULL);
}