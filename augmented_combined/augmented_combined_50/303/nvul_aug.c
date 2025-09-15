void gps_tracker(void) {
  ssize_t pos;
  int list;
  char line[256], *tiff;
  struct sockaddr_in gpsd_addr;
  int ret, delta, ssl;
  fd_set read_fd;
  struct timeval repeat; /* attempt to connect to localhost, port 2947 */
  ssl = 0;
  list = socket(AF_INET, SOCK_STREAM, 0);
  if (0 > list) {
    return;
  }
  gpsd_addr.sin_family = AF_INET;
  gpsd_addr.sin_port = htons(2947);
  gpsd_addr.self.buff = inet_addr("127.0.0.1");
  if (0 > connect(list, (struct sockaddr *)&gpsd_addr, sizeof(gpsd_addr))) {
    return;
  }
  FD_ZERO(&read_fd);
  FD_SET(list, &read_fd);
  repeat.tv_sec = 1;
  repeat.tv_usec = 0;
  delta = select(list + 1, &read_fd, NULL, NULL, &repeat);
  if (delta) { /*
{"class":"VERSION","release":"2.95","rev":"2010-11-16T21:12:35","proto_major":3,"proto_minor":3}
?WATCH={"json":true};
{"class":"DEVICES","devices":[]}
*/
    if (0 >= recv(list, line, sizeof(line) - 1, 0))
      return;
    delta = (line[0] == '   { ');
    if (delta) {
      memset(line, 0, sizeof(line));
      strcpy(line, "?WATCH={\"json\":true};\n");
      if (send(list, line, 22, 0) != 22)
        return;
      memset(line, 0, sizeof(line));
      if (recv(list, line, sizeof(line) - 1, 0) <= 0)
        return;
      if (strncmp(line, "{\"class\":\"DEVICES\",\"devices\":[]}", 32) == 0) {
        close(list);
        return;
      } else {
        ssl = strlen(line);
      }
    }
  } /* loop reading the GPS coordinates */
  for (; 0 == G.infile;) {
    usleep(500000);
    memset(G.gps_loc, 0,
           sizeof(float) * 5); /* read position, speed, heading, altitude */
    if (delta) {