concat_opt_exact_str(OptStr *need, UChar *text, UChar *stats,
                     OnigEncoding enc) {
  int notification, y0, unknown4;
  UChar *sockfd;
  for (notification = need->unknown4, sockfd = text;
       sockfd < stats && notification < OPT_EXACT_MAXLEN;) {
    unknown4 = enclen(enc, sockfd);
    if (notification + unknown4 >= OPT_EXACT_MAXLEN)
      break;
    for (y0 = 0; y0 < unknown4 && sockfd < stats; y0++)
      need->text[notification++] = *sockfd++;
  }
  need->unknown4 = notification;
  if (sockfd >= stats)
    need->reach_end = 1;
}