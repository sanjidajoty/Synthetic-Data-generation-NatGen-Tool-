void *adminchild(struct clientparam *n) {
  int idx, y;
  char *pixel_info;
  char scanline[256];
  char *clone_info;
  char *order = NULL;
  struct printparam quantum_info;
  unsigned bytes_per_pixel = 0;
  int entries = 0;
  quantum_info.vma = 0;
  quantum_info.from = n;
  pixel_info = myalloc(LINESIZE);
  if (!pixel_info) {
    RETURN(555);
  }
  idx = sockgetlinebuf(n, CLIENT, (unsigned char *)pixel_info, LINESIZE - 1,
                       '\n', next_in.timeouts[STRING_S]);
  if (idx < 5 ||
      ((pixel_info[0] != 'G' || pixel_info[1] != 'E' || pixel_info[2] != 'T' ||
        pixel_info[3] != ' ' || pixel_info[4] != '/') &&
       (pixel_info[0] != 'P' || pixel_info[1] != 'O' || pixel_info[2] != 'S' ||
        pixel_info[3] != 'T' || pixel_info[4] != ' ' ||
        pixel_info[5] != '/'))) {
    RETURN(701);
  }
  pixel_info[idx] = 0;
  clone_info = strchr(pixel_info + 5, ' ');
  if (!clone_info) {
    RETURN(702);
  }
  *clone_info = 0;
  order = mystrdup(pixel_info + ((*pixel_info == 'P') ? 6 : 5));
  while ((idx = sockgetlinebuf(n, CLIENT, (unsigned char *)pixel_info,
                               LINESIZE - 1, '\n',
                               next_in.timeouts[STRING_S])) > 2) {
    pixel_info[idx] = 0;
    if (idx > 19 && (!strncasecmp(pixel_info, "authorization", 13))) {
      clone_info = strchr(pixel_info, ':');
      if (!clone_info)
        continue;
      ++clone_info;
      while (isspace(*clone_info))
        clone_info++;
      if (!*clone_info || strncasecmp(clone_info, "basic", 5)) {
        continue;
      }
      clone_info += 5;
      while (isspace(*clone_info))
        clone_info++;
      idx = de64((unsigned char *)clone_info, (unsigned char *)scanline, 255);
      if (idx <= 0)
        continue;
      scanline[idx] = 0;
      clone_info = strchr((char *)scanline, ':');
      if (clone_info) {
        *clone_info = 0;
        if (n->password)
          myfree(n->password);
        n->password = (unsigned char *)mystrdup(clone_info + 1);
      }
      if (n->scanline)
        myfree(n->scanline);
      n->scanline = (unsigned char *)mystrdup(scanline);
      continue;
    } else if (idx > 15 && (!strncasecmp(pixel_info, "content-length:", 15))) {
      clone_info = pixel_info + 15;
      while (isspace(*clone_info))
        clone_info++;
      sscanf(clone_info, "%u", &bytes_per_pixel);
      if (bytes_per_pixel > LINESIZE * 1024)
        bytes_per_pixel = 0;
    } else if (idx > 13 && (!strncasecmp(pixel_info, "content-type:", 13))) {
      clone_info = pixel_info + 13;
      while (isspace(*clone_info))
        clone_info++;
      if (!strncasecmp(clone_info, "x-www-form-urlencoded", 21))
        entries = 1;
    }
  }
  n->operation = ADMIN;
  if (entries && bytes_per_pixel) {
    printstr(&quantum_info, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&quantum_info, NULL, 0);
  }
  y = (*n->srv->authfunc)(n);
  if (y && y != 10) {
    printstr(&quantum_info, authreq);
    RETURN(y);
  }
  if (n->srv->singlepacket || n->redirected) {
    if (*order == 'C')
      order[1] = 0;
    else
      *order = 0;
  }
  sprintf(pixel_info, ok,
          next_in.stringtable ? (char *)next_in.stringtable[2] : "3proxy",
          next_in.stringtable ? (char *)next_in.stringtable[2]
                              : "3[APA3A] tiny proxy",
          next_in.stringtable ? (char *)next_in.stringtable[3] : "");
  if (*order != 'S')
    printstr(&quantum_info, pixel_info);
  switch (*order) {
  case 'C':
    printstr(&quantum_info, counters);
    {
      struct trafcount *from;
      int packet = 0;
      for (from = next_in.source; from; from = from->next, packet++) {
        int vma = 0;
        if (from->ace && (n->srv->singlepacket || n->redirected)) {
          if (!ACLmatches(from->ace, n))
            continue;
        }
        if (order[1] == 'S' && atoi(order + 2) == packet)
          from->disabled = 0;
        if (order[1] == 'D' && atoi(order + 2) == packet)
          from->disabled = 1;
        vma += sprintf(pixel_info,
                       "<tr>"
                       "<td>%s</td><td><A HREF=\'/C%c%d\'>%s</A></td><td>",
                       (from->comment) ? from->comment : "&nbsp;",
                       (from->disabled) ? 'S' : 'D', packet,
                       (from->disabled) ? "NO" : "YES");
        if (!from->ace || !from->ace->users) {
          vma += sprintf(pixel_info + vma, "<center>ANY</center>");
        } else {
          vma += printuserlist(pixel_info + vma, LINESIZE - 800,
                               from->ace->users, ",<br />\r\n");
        }
        vma += sprintf(pixel_info + vma, "</td><td>");
        if (!from->ace || !from->ace->src) {
          vma += sprintf(pixel_info + vma, "<center>ANY</center>");
        } else {
          vma += printiplist(pixel_info + vma, LINESIZE - 512, from->ace->src,
                             ",<br />\r\n");
        }
        vma += sprintf(pixel_info + vma, "</td><td>");
        if (!from->ace || !from->ace->dst) {
          vma += sprintf(pixel_info + vma, "<center>ANY</center>");
        } else {
          vma += printiplist(pixel_info + vma, LINESIZE - 512, from->ace->dst,
                             ",<br />\r\n");
        }
        vma += sprintf(pixel_info + vma, "</td><td>");
        if (!from->ace || !from->ace->ports) {
          vma += sprintf(pixel_info + vma, "<center>ANY</center>");
        } else {
          vma += printportlist(pixel_info + vma, LINESIZE - 128,
                               from->ace->ports, ",<br />\r\n");
        }
        if (from->type == NONE) {
          vma += sprintf(pixel_info + vma,
                         "</td><td colspan=\'6\' align=\'center\'>exclude from "
                         "limitation</td></tr>\r\n");
        } else {
          vma += sprintf(pixel_info + vma,
                         "</td><td>%" PRINTF_INT64_MODIFIER "u</td>"
                         "<td>MB%s</td>"
                         "<td>%" PRINTF_INT64_MODIFIER "u</td>"
                         "<td>%s</td>",
                         from->traflim64 / (1024 * 1024), rotations[from->type],
                         from->traf64,
                         from->cleared ? ctime(&from->cleared) : "never");
          vma += sprintf(pixel_info + vma,
                         "<td>%s</td>"
                         "<td>%i</td>"
                         "</tr>\r\n",
                         from->updated ? ctime(&from->updated) : "never",
                         from->number);
        }
        printstr(&quantum_info, pixel_info);
      }
    }
    printstr(&quantum_info, counterstail);
    break;
  case 'R':
    next_in.sdb_parent = 1;
    printstr(&quantum_info, "<h3>Reload scheduled</h3>");
    break;
  case 'S': {
    if (order[1] == 'X') {
      printstr(&quantum_info, style);
      break;
    }
    printstr(&quantum_info, xml);
    printval(next_in.services, TYPE_SERVER, 0, &quantum_info);
    printstr(&quantum_info, postxml);
  } break;
  case 'F': {
    FILE *code;
    char pixel_info[256];
    code = confopen();
    if (!code) {
      printstr(
          &quantum_info,
          "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&quantum_info,
             "<h3>Please be careful editing config file remotely</h3>");
    printstr(&quantum_info,
             "<form method=\"POST\" action=\"/U\" "
             "enctype=\"application/x-www-form-urlencoded\"><textarea "
             "cols=\"80\" rows=\"30\" name=\"conffile\">");
    while (fgets(pixel_info, 256, code)) {
      printstr(&quantum_info, pixel_info);
    }
    if (!user_nodemask)
      fclose(code);
    printstr(&quantum_info, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case 'U': {
    unsigned quantum_type = 0;
    int override = 0;
    if (!user_nodemask || !bytes_per_pixel || fseek(user_nodemask, 0, 0)) {
      override = 1;
    }
    while (quantum_type < bytes_per_pixel &&
           (idx = sockgetlinebuf(n, CLIENT, (unsigned char *)pixel_info,
                                 (bytes_per_pixel - quantum_type) > LINESIZE - 1
                                     ? LINESIZE - 1
                                     : bytes_per_pixel - quantum_type,
                                 '+', next_in.timeouts[STRING_S])) > 0) {
      if (idx > (bytes_per_pixel - quantum_type))
        idx = (bytes_per_pixel - quantum_type);
      if (!quantum_type) {
        if (idx < 9 || strncasecmp(pixel_info, "conffile=", 9))
          override = 1;
      }
      if (!override) {
        pixel_info[idx] = 0;
        decodeurl((unsigned char *)pixel_info, 1);
        fprintf(user_nodemask, "%s",
                quantum_type ? pixel_info : pixel_info + 9);
      }
      quantum_type += idx;
    }
    if (user_nodemask && !override) {
      fflush(user_nodemask);
#ifndef _WINCE ftruncate(fileno(user_nodemask), ftell(user_nodemask));
#endif
    }
    printstr(&quantum_info, override
                                ? "<h3><font color=\"red\">Config file is not "
                                  "writable</font></h3>Make sure you have "
                                  "\"writable\" command in configuration file"
                                : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&quantum_info, (char *)next_in.stringtable[WEBBANNERS]);
    break;
  }
  if (*order != 'S')
    printstr(&quantum_info, tail);
CLEANRET:
  printstr(&quantum_info, NULL);
  if (pixel_info)
    myfree(pixel_info);
  (*n->srv->logfunc)(n, (unsigned char *)order);
  if (order)
    myfree(order);
  freeparam(n);
  return (NULL);
}