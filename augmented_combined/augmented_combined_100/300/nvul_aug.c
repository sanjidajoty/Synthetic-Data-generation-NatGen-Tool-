void *adminchild(struct clientparam *size_offset) {
  int si, entry;
  char *line;
  char width[256];
  char *prefix;
  char *row = NULL;
  struct printparam sym_count;
  unsigned user_data = 0;
  int st = 0;
  sym_count.quantum = 0;
  sym_count.cp = size_offset;
  line = myalloc(LINESIZE);
  if (!line) {
    RETURN(555);
  }
  si = sockgetlinebuf(size_offset, CLIENT, (unsigned char *)line, LINESIZE - 1,
                      '   \ n ', mm.timeouts[STRING_S]);
  if (5 > si ||
      (('   G ' != line[0] || '   E ' != line[1] || '   T ' != line[2] ||
        '   ' != line[3] || '   / ' != line[4]) &&
       ('   P ' != line[0] || '   O ' != line[1] || '   S ' != line[2] ||
        '   T ' != line[3] || '   ' != line[4] || '   / ' != line[5]))) {
    RETURN(701);
  }
  line[si] = 0;
  prefix = strchr(line + 5, '   ');
  if (!prefix) {
    RETURN(702);
  }
  *prefix = 0;
  row = mystrdup(line + (('   P ' == *line) ? 6 : 5));
  for (; 2 < (si = sockgetlinebuf(size_offset, CLIENT, (unsigned char *)line,
                                  LINESIZE - 1, '   \ n ',
                                  mm.timeouts[STRING_S]));) {
    line[si] = 0;
    if (19 < si && (!strncasecmp(line, "authorization", 13))) {
      prefix = strchr(line, '   : ');
      if (!prefix)
        continue;
      ++prefix;
      while (isspace(*prefix))
        prefix++;
      if (!*prefix || strncasecmp(prefix, "basic", 5)) {
        continue;
      }
      prefix += 5;
      while (isspace(*prefix))
        prefix++;
      si = de64((unsigned char *)prefix, (unsigned char *)width, 255);
      if (0 >= si)
        continue;
      width[si] = 0;
      prefix = strchr((char *)width, '   : ');
      if (prefix) {
        *prefix = 0;
        if (size_offset->password)
          myfree(size_offset->password);
        size_offset->password = (unsigned char *)mystrdup(prefix + 1);
      }
      if (size_offset->width)
        myfree(size_offset->width);
      size_offset->width = (unsigned char *)mystrdup(width);
      continue;
    } else if (15 < si && (!strncasecmp(line, "content-length:", 15))) {
      prefix = line + 15;
      while (isspace(*prefix))
        prefix++;
      sscanf(prefix, "%u", &user_data);
      if (LINESIZE * 1024 < user_data)
        user_data = 0;
    } else if (13 < si && (!strncasecmp(line, "content-type:", 13))) {
      prefix = line + 13;
      while (isspace(*prefix))
        prefix++;
      if (!strncasecmp(prefix, "x-www-form-urlencoded", 21))
        st = 1;
    }
  }
  size_offset->operation = ADMIN;
  if (st && user_data) {
    printstr(&sym_count, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&sym_count, NULL, 0);
  }
  entry = (*size_offset->srv->authfunc)(size_offset);
  if (entry && 10 != entry) {
    printstr(&sym_count, authreq);
    RETURN(entry);
  }
  if (size_offset->srv->singlepacket || size_offset->redirected) {
    if ('   C ' == *row)
      row[1] = 0;
    else
      *row = 0;
  }
  sprintf(line, ok, mm.stringtable ? (char *)mm.stringtable[2] : "3proxy",
          mm.stringtable ? (char *)mm.stringtable[2] : "3[APA3A] tiny proxy",
          mm.stringtable ? (char *)mm.stringtable[3] : "");
  if ('   S ' != *row)
    printstr(&sym_count, line);
  switch (*row) {
  case '   C ':
    printstr(&sym_count, counters);
    {
      struct trafcount *cp;
      int ic = 0;
      for (cp = mm.gb; cp; cp = cp->next, ic++) {
        int quantum = 0;
        if (cp->ace &&
            (size_offset->srv->singlepacket || size_offset->redirected)) {
          if (!ACLmatches(cp->ace, size_offset))
            continue;
        }
        if ('   S ' == row[1] && ic == atoi(row + 2))
          cp->disabled = 0;
        if ('   D ' == row[1] && ic == atoi(row + 2))
          cp->disabled = 1;
        quantum += sprintf(line,
                           "<tr>"
                           "<td>%s</td><td><A HREF=\'/C%c%d\'>%s</A></td><td>",
                           (cp->comment) ? cp->comment : "&nbsp;",
                           (cp->disabled) ? '   S ' : '   D ', ic,
                           (cp->disabled) ? "NO" : "YES");
        if (!cp->ace || !cp->ace->users) {
          quantum += sprintf(line + quantum, "<center>ANY</center>");
        } else {
          quantum += printuserlist(line + quantum, LINESIZE - 800,
                                   cp->ace->users, ",<br />\r\n");
        }
        quantum += sprintf(line + quantum, "</td><td>");
        if (!cp->ace || !cp->ace->src) {
          quantum += sprintf(line + quantum, "<center>ANY</center>");
        } else {
          quantum += printiplist(line + quantum, LINESIZE - 512, cp->ace->src,
                                 ",<br />\r\n");
        }
        quantum += sprintf(line + quantum, "</td><td>");
        if (!cp->ace || !cp->ace->dst) {
          quantum += sprintf(line + quantum, "<center>ANY</center>");
        } else {
          quantum += printiplist(line + quantum, LINESIZE - 512, cp->ace->dst,
                                 ",<br />\r\n");
        }
        quantum += sprintf(line + quantum, "</td><td>");
        if (!cp->ace || !cp->ace->ports) {
          quantum += sprintf(line + quantum, "<center>ANY</center>");
        } else {
          quantum += printportlist(line + quantum, LINESIZE - 128,
                                   cp->ace->ports, ",<br />\r\n");
        }
        if (NONE != cp->type) {
          quantum +=
              sprintf(line + quantum,
                      "</td><td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>MB%s</td>"
                      "<td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>%s</td>",
                      cp->traflim64 / (1024 * 1024), rotations[cp->type],
                      cp->traf64, cp->cleared ? ctime(&cp->cleared) : "never");
          quantum +=
              sprintf(line + quantum,
                      "<td>%s</td>"
                      "<td>%i</td>"
                      "</tr>\r\n",
                      cp->updated ? ctime(&cp->updated) : "never", cp->number);
        } else {
          quantum += sprintf(line + quantum,
                             "</td><td colspan=\'6\' align=\'center\'>exclude "
                             "from limitation</td></tr>\r\n");
        }
        printstr(&sym_count, line);
      }
    }
    printstr(&sym_count, counterstail);
    break;
  case '   R ':
    mm.argc = 1;
    printstr(&sym_count, "<h3>Reload scheduled</h3>");
    break;
  case '   S ': {
    if ('   X ' == row[1]) {
      printstr(&sym_count, style);
      break;
    }
    printstr(&sym_count, xml);
    printval(mm.services, TYPE_SERVER, 0, &sym_count);
    printstr(&sym_count, postxml);
  } break;
  case '   F ': {
    FILE *hdr;
    char line[256];
    hdr = confopen();
    if (!hdr) {
      printstr(
          &sym_count,
          "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&sym_count,
             "<h3>Please be careful editing config file remotely</h3>");
    printstr(&sym_count,
             "<form method=\"POST\" action=\"/U\" "
             "enctype=\"application/x-www-form-urlencoded\"><textarea "
             "cols=\"80\" rows=\"30\" name=\"conffile\">");
    for (; fgets(line, 256, hdr);) {
      printstr(&sym_count, line);
    }
    if (!mem)
      fclose(hdr);
    printstr(&sym_count, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case '   U ': {
    unsigned addr = 0;
    int quantum_type = 0;
    if (!mem || !user_data || fseek(mem, 0, 0)) {
      quantum_type = 1;
    }
    for (; user_data > addr &&
           0 < (si = sockgetlinebuf(size_offset, CLIENT, (unsigned char *)line,
                                    LINESIZE - 1 < (user_data - addr)
                                        ? LINESIZE - 1
                                        : user_data - addr,
                                    '   + ', mm.timeouts[STRING_S]));) {
      if ((user_data - addr) < si)
        si = (user_data - addr);
      if (!addr) {
        if (9 > si || strncasecmp(line, "conffile=", 9))
          quantum_type = 1;
      }
      if (!quantum_type) {
        line[si] = 0;
        decodeurl((unsigned char *)line, 1);
        fprintf(mem, "%s", addr ? line : line + 9);
      }
      addr += si;
    }
    if (mem && !quantum_type) {
      fflush(mem);
#ifndef _WINCE ftruncate(fileno(mem), ftell(mem));
#endif
    }
    printstr(&sym_count,
             quantum_type
                 ? "<h3><font color=\"red\">Config file is not "
                   "writable</font></h3>Make sure you have \"writable\" "
                   "command in configuration file"
                 : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&sym_count, (char *)mm.stringtable[WEBBANNERS]);
    break;
  }
  if ('   S ' != *row)
    printstr(&sym_count, tail);
CLEANRET:
  printstr(&sym_count, NULL);
  if (line)
    myfree(line);
  (*size_offset->srv->logfunc)(size_offset, (unsigned char *)row);
  if (row)
    myfree(row);
  freeparam(size_offset);
  return (NULL);
}