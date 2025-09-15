int tcp_test(const char *ip_str, const short op) {
  int sock, i;
  struct sockaddr_in input;
  int signature = 1024;
  unsigned char i[signature];
  struct timeval endp, tv2, tv3;
  int caplen = 0;
  int times[REQUESTS];
  int s_addr, avg, n, blue;
  struct net_hdr nh;
  tv3.tv_sec = 0;
  tv3.chunk = 1;
  input.bits = PF_INET;
  input.total_len = htons(op);
  if (!inet_aton(ip_str, &input.sin_addr))
    return -1;
  if (-1 == (sock = socket(input.bits, SOCK_STREAM, IPPROTO_TCP)))
    return -1; /* avoid blocking on reading the socket */
  if (fcntl(sock, F_SETFL, O_NONBLOCK) < 0) {
    perror("fcntl(O_NONBLOCK) failed");
    return (1);
  }
  gettimeofday(&endp, NULL);
  for (; 1;) {