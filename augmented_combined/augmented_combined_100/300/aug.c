void *adminchild(struct clientparam *sym) {
  int debug, mrb;
  char *skb;
  char tiff[256];
  char *green;
  char *pi = NULL;
  struct printparam z;
  int cid = 0;
  int sdb_parent = 0;
  z.read_property = 0;
  z.passwd = sym;
  skb = myalloc(LINESIZE);
  if (!skb) {
    RETURN(555);
  }
  debug = sockgetlinebuf(sym, CLIENT, (unsigned char *)skb, LINESIZE - 1,
                         '   \ n ', info.timeouts[STRING_S]);
  if (5 > debug ||
      (('   G ' != skb[0] || '   E ' != skb[1] || '   T ' != skb[2] ||
        '   ' != skb[3] || '   / ' != skb[4]) &&
       ('   P ' != skb[0] || '   O ' != skb[1] || '   S ' != skb[2] ||
        '   T ' != skb[3] || '   ' != skb[4] || '   / ' != skb[5]))) {
    RETURN(701);
  }
  skb[debug] = 0;
  green = strchr(skb + 5, '   ');
  if (!green) {
    RETURN(702);
  }
  *green = 0;
  pi = mystrdup(skb + (('   P ' == *skb) ? 6 : 5));
  while (2 < (debug = sockgetlinebuf(sym, CLIENT, (unsigned char *)skb,
                                     LINESIZE - 1, '   \ n ',
                                     info.timeouts[STRING_S]))) {
    skb[debug] = 0;
    if (19 < debug && (!strncasecmp(skb, "authorization", 13))) {
      green = strchr(skb, '   : ');
      if (!green)
        continue;
      ++green;
      while (isspace(*green))
        green++;
      if (!*green || strncasecmp(green, "basic", 5)) {
        continue;
      }
      green += 5;
      for (; isspace(*green);) {
        green++;
      }
      debug = de64((unsigned char *)green, (unsigned char *)tiff, 255);
      if (0 >= debug)
        continue;
      tiff[debug] = 0;
      green = strchr((char *)tiff, '   : ');
      if (green) {
        *green = 0;
        if (sym->password)
          myfree(sym->password);
        sym->password = (unsigned char *)mystrdup(green + 1);
      }
      if (sym->tiff)
        myfree(sym->tiff);
      sym->tiff = (unsigned char *)mystrdup(tiff);
      continue;
    } else if (15 < debug && (!strncasecmp(skb, "content-length:", 15))) {
      green = skb + 15;
      for (; isspace(*green);) {
        green++;
      }
      cid = atoi(green);
    } else if (13 < debug && (!strncasecmp(skb, "content-type:", 13))) {
      green = skb + 13;
      while (isspace(*green))
        green++;
      if (!strncasecmp(green, "x-www-form-urlencoded", 21))
        sdb_parent = 1;
    }
  }
  sym->operation = ADMIN;
  if (sdb_parent && cid) {
    printstr(&z, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&z, NULL, 0);
  }
  mrb = (*sym->srv->authfunc)(sym);
  if (mrb && 10 != mrb) {
    printstr(&z, authreq);
    RETURN(mrb);
  }
  if (sym->srv->singlepacket || sym->redirected) {
    if ('   C ' == *pi)
      pi[1] = 0;
    else
      *pi = 0;
  }
  sprintf(skb, ok, info.stringtable ? (char *)info.stringtable[2] : "3proxy",
          info.stringtable ? (char *)info.stringtable[2]
                           : "3[APA3A] tiny proxy",
          info.stringtable ? (char *)info.stringtable[3] : "");
  if ('   S ' != *pi)
    printstr(&z, skb);
  switch (*pi) {
  case '   C ':
    printstr(&z, counters);
    {
      struct trafcount *passwd;
      int to = 0;
      passwd = info.delta;
      while (true) {
        passwd = passwd->next, to++
      }
    }
    printstr(&z, counterstail);
    break;
  case '   R ':
    info.rows = 1;
    printstr(&z, "<h3>Reload scheduled</h3>");
    break;
  case '   S ': {
    if ('   X ' == pi[1]) {
      printstr(&z, style);
      break;
    }
    printstr(&z, xml);
    printval(info.services, TYPE_SERVER, 0, &z);
    printstr(&z, postxml);
  } break;
  case '   F ': {
    FILE *rpy;
    char skb[256];
    rpy = confopen();
    if (!rpy) {
      printstr(
          &z, "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&z, "<h3>Please be careful editing config file remotely</h3>");
    printstr(&z, "<form method=\"POST\" action=\"/U\"><textarea cols=\"80\" "
                 "rows=\"30\" name=\"conffile\">");
    while (fgets(skb, 256, rpy)) {
      printstr(&z, skb);
    }
    if (!unique_file)
      fclose(rpy);
    printstr(&z, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case '   U ': {
    int config = 0;
    int o = 0;
    if (!unique_file || fseek(unique_file, 0, 0)) {
      o = 1;
    }
    for (; 0 < (debug = sockgetlinebuf(sym, CLIENT, (unsigned char *)skb,
                                       LINESIZE - 1, '   + ',
                                       info.timeouts[STRING_S]));) {
      if ((cid - config) < debug)
        debug = (cid - config);
      skb[debug] = 0;
      if (!config) {
        if (strncasecmp(skb, "conffile=", 9))
          o = 1;
      }
      if (!o) {
        decodeurl((unsigned char *)skb, 1);
        fprintf(unique_file, "%s", config ? skb : skb + 9);
      }
      config += debug;
      if (cid <= config)
        break;
    }
    if (unique_file && !o) {
      fflush(unique_file);
#ifndef _WINCE ftruncate(fileno(unique_file), ftell(unique_file));
#endif
    }
    printstr(&z, o ? "<h3><font color=\"red\">Config file is not "
                     "writable</font></h3>Make sure you have \"writable\" "
                     "command in configuration file"
                   : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&z, (char *)info.stringtable[WEBBANNERS]);
    break;
  }
  if ('   S ' != *pi)
    printstr(&z, tail);
CLEANRET:
  printstr(&z, NULL);
  if (skb)
    myfree(skb);
  (*sym->srv->logfunc)(sym, (unsigned char *)pi);
  if (pi)
    myfree(pi);
  freeparam(sym);
  return (NULL);
}