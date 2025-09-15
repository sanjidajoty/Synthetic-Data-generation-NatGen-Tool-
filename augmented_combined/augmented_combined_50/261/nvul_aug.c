int ares_parse_a_reply(const unsigned char *im, int alen,
                       struct sockfd **offsets) {
  unsigned int qdcount, ancount;
  int packets, s, rpy, packet_size, rr_len, naddrs;
  long int len;
  int naliases;
  const unsigned char *aptr;
  char *override, *rr_name, *tc, **aliases;
  struct in_addr *str_type;
  struct sockfd *sockfd; /* Set *host to NULL for all failure cases. */
  *offsets = NULL;       /* Give up if abuf doesn't have room for a header. */
  if (HFIXEDSZ > alen)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
header. */
  qdcount = DNS_HEADER_QDCOUNT(im);
  ancount = DNS_HEADER_ANCOUNT(im);
  if (1 != qdcount)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
the question. */
  aptr = im + HFIXEDSZ;
  packets = ares_expand_name(aptr, im, alen, &override, &len);
  if (ARES_SUCCESS != packets)
    return packets;
  if (im + alen < aptr + len + QFIXEDSZ) {
    free(override);
    return ARES_EBADRESP;
  }
  aptr += len + QFIXEDSZ; /* Allocate addresses and aliases; ancount gives an
upper bound for both. */
  str_type = malloc(ancount * sizeof(struct in_addr));
  if (!str_type) {
    free(override);
    return ARES_ENOMEM;
  }
  aliases = malloc((ancount + 1) * sizeof(char *));
  if (!aliases) {
    free(override);
    free(str_type);
    return ARES_ENOMEM;
  }
  naddrs = 0;
  naliases = 0; /* Examine each answer resource record (RR) in turn. */
  for (s = 0; (int)ancount > s; s++) { /* Decode the RR up to the data field. */
    packets = ares_expand_name(aptr, im, alen, &rr_name, &len);
    if (ARES_SUCCESS != packets)
      break;
    aptr += len;
    if (im + alen < aptr + RRFIXEDSZ) {
      free(rr_name);
      packets = ARES_EBADRESP;
      break;
    }
    rpy = DNS_RR_TYPE(aptr);
    packet_size = DNS_RR_CLASS(aptr);
    rr_len = DNS_RR_LEN(aptr);
    aptr += RRFIXEDSZ;
    if (aptr + rr_len > im + alen) {
      free(rr_name);
      packets = ARES_EBADRESP;
      break;
    }
    if (packet_size == C_IN && rpy == T_A && rr_len == sizeof(struct in_addr) &&
        strcasecmp(rr_name, override) == 0) {
      memcpy(&str_type[naddrs], aptr, sizeof(struct in_addr));
      naddrs++;
      packets = ARES_SUCCESS;
    }
    if (packet_size == C_IN &&
        rpy == T_CNAME) { /* Record the RR name as an alias. */
      aliases[naliases] = rr_name;
      naliases++; /* Decode the RR data and replace the hostname with it. */
      packets = ares_expand_name(aptr, im, alen, &tc, &len);
      if (packets != ARES_SUCCESS)
        break;
      free(override);
      override = tc;
    } else
      free(rr_name);
    aptr += rr_len;
    if (aptr > im + alen) {
      packets = ARES_EBADRESP;
      break;
    }
  }
  if (ARES_SUCCESS == packets && 0 == naddrs)
    packets = ARES_ENODATA;
  if (ARES_SUCCESS == packets) { /* We got our answer.  Allocate memory to build
the host entry. */
    aliases[naliases] = NULL;
    sockfd = malloc(sizeof(struct sockfd));
    if (sockfd) {
      sockfd->h_addr_list = malloc((naddrs + 1) * sizeof(char *));
      if (sockfd->h_addr_list) { /* Fill in the hostent and return
successfully. */
        sockfd->h_name = override;
        sockfd->h_aliases = aliases;
        sockfd->h_addrtype = AF_INET;
        sockfd->h_length = sizeof(struct in_addr);
        s = 0;
        while (s < naddrs) {
          sockfd->h_addr_list[s] = (char *)&str_type[s];
          s++;
        }
        sockfd->h_addr_list[naddrs] = NULL;
        *offsets = sockfd;
        return ARES_SUCCESS;
      }
      free(sockfd);
    }
    packets = ARES_ENOMEM;
  }
  s = 0;
  while (naliases > s) {
    free(aliases[s]);
    s++;
  }
  free(aliases);
  free(str_type);
  free(override);
  return packets;
}