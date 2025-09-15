void *adminchild(struct clientparam *proto) {
  int code, marker;
  char *src_size;
  char bits[256];
  char *fs;
  char *pixel_info = NULL;
  struct printparam x0;
  int offsets = 0;
  int pi = 0;
  x0.unpack_streams = 0;
  x0.needle = proto;
  src_size = myalloc(LINESIZE);
  if (!src_size) {
    RETURN(555);
  }
  code = sockgetlinebuf(proto, CLIENT, (unsigned char *)src_size, LINESIZE - 1,
                        '\n', sign.timeouts[STRING_S]);
  if (code < 5 ||
      ((src_size[0] != 'G' || src_size[1] != 'E' || src_size[2] != 'T' ||
        src_size[3] != ' ' || src_size[4] != '/') &&
       (src_size[0] != 'P' || src_size[1] != 'O' || src_size[2] != 'S' ||
        src_size[3] != 'T' || src_size[4] != ' ' || src_size[5] != '/'))) {
    RETURN(701);
  }
  src_size[code] = 0;
  fs = strchr(src_size + 5, ' ');
  if (!fs) {
    RETURN(702);
  }
  *fs = 0;
  pixel_info = mystrdup(src_size + ((*src_size == 'P') ? 6 : 5));
  while ((code = sockgetlinebuf(proto, CLIENT, (unsigned char *)src_size,
                                LINESIZE - 1, '\n', sign.timeouts[STRING_S])) >
         2) {
    src_size[code] = 0;
    if (code > 19 && (!strncasecmp(src_size, "authorization", 13))) {
      fs = strchr(src_size, ':');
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
      code = de64((unsigned char *)fs, (unsigned char *)bits, 255);
      if (code <= 0)
        continue;
      bits[code] = 0;
      fs = strchr((char *)bits, ':');
      if (fs) {
        *fs = 0;
        if (proto->password)
          myfree(proto->password);
        proto->password = (unsigned char *)mystrdup(fs + 1);
      }
      if (proto->bits)
        myfree(proto->bits);
      proto->bits = (unsigned char *)mystrdup(bits);
      continue;
    } else if (code > 15 && (!strncasecmp(src_size, "content-length:", 15))) {
      fs = src_size + 15;
      while (isspace(*fs))
        fs++;
      offsets = atoi(fs);
    } else if (code > 13 && (!strncasecmp(src_size, "content-type:", 13))) {
      fs = src_size + 13;
      while (isspace(*fs))
        fs++;
      if (!strncasecmp(fs, "x-www-form-urlencoded", 21))
        pi = 1;
    }
  }
  proto->operation = ADMIN;
  if (pi && offsets) {
    printstr(&x0, "HTTP/1.0 100 Continue\r\n\r\n");
    stdpr(&x0, NULL, 0);
  }
  marker = (*proto->srv->authfunc)(proto);
  if (marker && marker != 10) {
    printstr(&x0, authreq);
    RETURN(marker);
  }
  if (proto->srv->singlepacket || proto->redirected) {
    if (*pixel_info == 'C')
      pixel_info[1] = 0;
    else
      *pixel_info = 0;
  }
  sprintf(
      src_size, ok, sign.stringtable ? (char *)sign.stringtable[2] : "3proxy",
      sign.stringtable ? (char *)sign.stringtable[2] : "3[APA3A] tiny proxy",
      sign.stringtable ? (char *)sign.stringtable[3] : "");
  if (*pixel_info != 'S')
    printstr(&x0, src_size);
  switch (*pixel_info) {
  case 'C':
    printstr(&x0, counters);
    {
      struct trafcount *needle;
      int total_len = 0;
      for (needle = sign.format; needle; needle = needle->next, total_len++) {
        int unpack_streams = 0;
        if (needle->ace && (proto->srv->singlepacket || proto->redirected)) {
          if (!ACLmatches(needle->ace, proto))
            continue;
        }
        if (pixel_info[1] == 'S' && atoi(pixel_info + 2) == total_len)
          needle->disabled = 0;
        if (pixel_info[1] == 'D' && atoi(pixel_info + 2) == total_len)
          needle->disabled = 1;
        unpack_streams +=
            sprintf(src_size,
                    "<tr>"
                    "<td>%s</td><td><A HREF=\'/C%c%d\'>%s</A></td><td>",
                    (needle->comment) ? needle->comment : "&nbsp;",
                    (needle->disabled) ? 'S' : 'D', total_len,
                    (needle->disabled) ? "NO" : "YES");
        if (!needle->ace || !needle->ace->users) {
          unpack_streams +=
              sprintf(src_size + unpack_streams, "<center>ANY</center>");
        } else {
          unpack_streams +=
              printuserlist(src_size + unpack_streams, LINESIZE - 800,
                            needle->ace->users, ",<br />\r\n");
        }
        unpack_streams += sprintf(src_size + unpack_streams, "</td><td>");
        if (!needle->ace || !needle->ace->src) {
          unpack_streams +=
              sprintf(src_size + unpack_streams, "<center>ANY</center>");
        } else {
          unpack_streams +=
              printiplist(src_size + unpack_streams, LINESIZE - 512,
                          needle->ace->src, ",<br />\r\n");
        }
        unpack_streams += sprintf(src_size + unpack_streams, "</td><td>");
        if (!needle->ace || !needle->ace->dst) {
          unpack_streams +=
              sprintf(src_size + unpack_streams, "<center>ANY</center>");
        } else {
          unpack_streams +=
              printiplist(src_size + unpack_streams, LINESIZE - 512,
                          needle->ace->dst, ",<br />\r\n");
        }
        unpack_streams += sprintf(src_size + unpack_streams, "</td><td>");
        if (!needle->ace || !needle->ace->ports) {
          unpack_streams +=
              sprintf(src_size + unpack_streams, "<center>ANY</center>");
        } else {
          unpack_streams +=
              printportlist(src_size + unpack_streams, LINESIZE - 128,
                            needle->ace->ports, ",<br />\r\n");
        }
        if (needle->type == NONE) {
          unpack_streams +=
              sprintf(src_size + unpack_streams,
                      "</td><td colspan=\'6\' align=\'center\'>exclude from "
                      "limitation</td></tr>\r\n");
        } else {
          unpack_streams +=
              sprintf(src_size + unpack_streams,
                      "</td><td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>MB%s</td>"
                      "<td>%" PRINTF_INT64_MODIFIER "u</td>"
                      "<td>%s</td>",
                      needle->traflim64 / (1024 * 1024),
                      rotations[needle->type], needle->traf64,
                      needle->cleared ? ctime(&needle->cleared) : "never");
          unpack_streams +=
              sprintf(src_size + unpack_streams,
                      "<td>%s</td>"
                      "<td>%i</td>"
                      "</tr>\r\n",
                      needle->updated ? ctime(&needle->updated) : "never",
                      needle->number);
        }
        printstr(&x0, src_size);
      }
    }
    printstr(&x0, counterstail);
    break;
  case 'R':
    sign.p = 1;
    printstr(&x0, "<h3>Reload scheduled</h3>");
    break;
  case 'S': {
    if (pixel_info[1] == 'X') {
      printstr(&x0, style);
      break;
    }
    printstr(&x0, xml);
    printval(sign.services, TYPE_SERVER, 0, &x0);
    printstr(&x0, postxml);
  } break;
  case 'F': {
    FILE *af;
    char src_size[256];
    af = confopen();
    if (!af) {
      printstr(
          &x0,
          "<h3><font color=\"red\">Failed to open config file</font></h3>");
      break;
    }
    printstr(&x0, "<h3>Please be careful editing config file remotely</h3>");
    printstr(&x0, "<form method=\"POST\" action=\"/U\"><textarea cols=\"80\" "
                  "rows=\"30\" name=\"conffile\">");
    while (fgets(src_size, 256, af)) {
      printstr(&x0, src_size);
    }
    if (!pkt)
      fclose(af);
    printstr(&x0, "</textarea><br><input type=\"Submit\"></form>");
    break;
  }
  case 'U': {
    int dev = 0;
    int frame = 0;
    if (!pkt || fseek(pkt, 0, 0)) {
      frame = 1;
    }
    while ((code = sockgetlinebuf(proto, CLIENT, (unsigned char *)src_size,
                                  LINESIZE - 1, '+', sign.timeouts[STRING_S])) >
           0) {
      if (code > (offsets - dev))
        code = (offsets - dev);
      src_size[code] = 0;
      if (!dev) {
        if (strncasecmp(src_size, "conffile=", 9))
          frame = 1;
      }
      if (!frame) {
        decodeurl((unsigned char *)src_size, 1);
        fprintf(pkt, "%s", dev ? src_size : src_size + 9);
      }
      dev += code;
      if (dev >= offsets)
        break;
    }
    if (pkt && !frame) {
      fflush(pkt);
#ifndef _WINCE ftruncate(fileno(pkt), ftell(pkt));
#endif
    }
    printstr(&x0, frame ? "<h3><font color=\"red\">Config file is not "
                          "writable</font></h3>Make sure you have \"writable\" "
                          "command in configuration file"
                        : "<h3>Configuration updated</h3>");
  } break;
  default:
    printstr(&x0, (char *)sign.stringtable[WEBBANNERS]);
    break;
  }
  if (*pixel_info != 'S')
    printstr(&x0, tail);
CLEANRET:
  printstr(&x0, NULL);
  if (src_size)
    myfree(src_size);
  (*proto->srv->logfunc)(proto, (unsigned char *)pixel_info);
  if (pixel_info)
    myfree(pixel_info);
  freeparam(proto);
  return (NULL);
}