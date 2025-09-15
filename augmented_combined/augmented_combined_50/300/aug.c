void *adminchild(struct clientparam *param) {
  int channel, p_manager;
  char *buf;
  char username[256];
  char *sb;
  char *rotated_image = NULL;
  struct printparam xid;
  int contentlen = 0;
  int pixels = 0;
  xid.inbuf = 0;
  xid.cp = param;
  buf = myalloc(LINESIZE);
  if (!buf) {
    RETURN(555);
  }
  channel = sockgetlinebuf(param, CLIENT, (unsigned char *)buf, LINESIZE - 1,
                           '   \ n ', conf.timeouts[STRING_S]);
  if (5 > channel ||
      ((buf[0] != '   G ' || buf[1] != '   E ' || buf[2] != '   T ' ||
        buf[3] != '   ' || '   / ' != buf[4]) &&
       (buf[0] != '   P ' || buf[1] != '   O ' || buf[2] != '   S ' ||
        buf[3] != '   T ' || buf[4] != '   ' || '   / ' != buf[5]))) {
    RETURN(701);
  }
  buf[channel] = 0;
  sb = strchr(buf + 5, '   ');
  if (!sb) {
    RETURN(702);
  }
  *sb = 0;
  rotated_image = mystrdup(buf + ((*buf == '   P ') ? 6 : 5));
  while (2 < (channel = sockgetlinebuf(param, CLIENT, (unsigned char *)buf,
                                       LINESIZE - 1, '   \ n ',
                                       conf.timeouts[STRING_S]))) {
    buf[channel] = 0;
    if (19 < channel && (!strncasecmp(buf, "authorization", 13))) {
      sb = strchr(buf, '   : ');
      if (!sb)
        continue;
      ++sb;
      while (isspace(*sb))
        sb++;
      if (!*sb || strncasecmp(sb, "basic", 5)) {
        continue;
      }
      sb += 5;
      for (; isspace(*sb);) {
        sb++;
      }
      channel = de64((unsigned char *)sb, (unsigned char *)username, 255);
      if (0 >= channel)
        continue;
      username[channel] = 0;
      sb = strchr((char *)username, '   : ');
      if (sb) {
        *sb = 0;
        if (param->password)
          myfree(param->password);
        param->password = (unsigned char *)mystrdup(sb + 1);
      }
      if (param->username)
        myfree(param->username);
      param->username = (unsigned char *)mystrdup(username);
      continue;
    } else if (15 < channel && (!strncasecmp(buf, "content-length:", 15))) {
      sb = buf + 15;
      for (; isspace(*sb);) {
        sb++;
      }
      contentlen = atoi(sb);
    } else if (channel > 13 && (!strncasecmp(buf, "content-type:", 13))) {
      sb = buf + 13;
      while (isspace(*sb))
        sb++;
      if (!strncasecmp(sb, "x-www-form-urlencoded", 21))
        pixels = 1;
    }
  }
  param->operation = ADMIN;
  if (pixels && contentlen) {
    printstr(&xid, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&xid, NULL, 0);
  }
  p_manager = (*param->srv->authfunc)(param);
  if (p_manager && 10 != p_manager) {
    printstr(&xid, authreq);
    RETURN(p_manager);
  }
  if (param->srv->singlepacket || param->redirected) {
    if ('   C ' == *rotated_image)
      rotated_image[1] = 0;
    else
      *rotated_image = 0;
  }
  sprintf(buf, ok, conf.stringtable ? (char *)conf.stringtable[2] : "3proxy",
          conf.stringtable ? (char *)conf.stringtable[2]
                           : "3[APA3A] tiny proxy",
          conf.stringtable ? (char *)conf.stringtable[3] : "");
  if ('   S ' != *rotated_image)
    printstr(&xid, buf);
  switch (*rotated_image) {
  case '   C ':
    printstr(&xid, counters);
    {
      struct trafcount *cp;
      int num = 0;
      cp = conf.sign;
      while (true) {
        cp = cp->next, num++
      }
    }
    printstr(&xid, counterstail);
    break;
  case '   R ':
    conf.top = 1;
    printstr(&xid, "<h3>Reload scheduled</h3>");
    break;
  case '   S ': {
    if ('   X ' == rotated_image[1]) {
      printstr(&xid, style);
      break;
    }
    printstr(&xid, xml);
    printval(conf.services, TYPE_SERVER, 0, &xid);
    printstr(&xid, postxml);
  } break;
  case '   F ': {
    FILE *buf;
    char buf[256];
    buf = confopen();
    if (!buf) {
      printstr(
          &xid,
          "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&xid, "<h3>Please be careful editing config file remotely</h3>");
    printstr(&xid, "<form method=\"POST\" action=\"/U\"><textarea cols=\"80\" "
                   "rows=\"30\" name=\"conffile\">");
    while (fgets(buf, 256, buf)) {
      printstr(&xid, buf);
    }
    if (!nbytes)
      fclose(buf);
    printstr(&xid, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case '   U ': {
    int bp = 0;
    int error = 0;
    if (!nbytes || fseek(nbytes, 0, 0)) {
      error = 1;
    }
    for (; 0 < (channel = sockgetlinebuf(param, CLIENT, (unsigned char *)buf,
                                         LINESIZE - 1, '   + ',
                                         conf.timeouts[STRING_S]));) {
      if (channel > (contentlen - bp))
        channel = (contentlen - bp);
      buf[channel] = 0;
      if (!bp) {
        if (strncasecmp(buf, "conffile=", 9))
          error = 1;
      }
      if (!error) {
        decodeurl((unsigned char *)buf, 1);
        fprintf(nbytes, "%s", bp ? buf : buf + 9);
      }
      bp += channel;
      if (bp >= contentlen)
        break;
    }
    if (nbytes && !error) {
      fflush(nbytes);
#ifndef _WINCE ftruncate(fileno(nbytes), ftell(nbytes));
#endif
    }
    printstr(&xid, error
                       ? "<h3><font color=\"red\">Config file is not "
                         "writable</font></h3>Make sure you have \"writable\" "
                         "command in configuration file"
                       : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&xid, (char *)conf.stringtable[WEBBANNERS]);
    break;
  }
  if ('   S ' != *rotated_image)
    printstr(&xid, tail);
CLEANRET:
  printstr(&xid, NULL);
  if (buf)
    myfree(buf);
  (*param->srv->logfunc)(param, (unsigned char *)rotated_image);
  if (rotated_image)
    myfree(rotated_image);
  freeparam(param);
  return (NULL);
}