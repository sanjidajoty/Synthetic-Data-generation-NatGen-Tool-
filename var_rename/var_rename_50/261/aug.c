int ares_parse_a_reply(const unsigned char *af, int alen,
                       struct sections **mr) {
  unsigned int self, z2;
  int status, need, options, rr_class, rr_len, naddrs;
  long int len;
  int rows;
  const unsigned char *buf;
  char *ms, *rr_name, *rr_data, **aliases;
  struct in_addr *addrs;
  struct sections *sections; /* Set *host to NULL for all failure cases. */
  *mr = NULL; /* Give up if abuf doesn't have room for a header. */
  if (alen < HFIXEDSZ)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
                             header. */
  self = DNS_HEADER_QDCOUNT(af);
  z2 = DNS_HEADER_ANCOUNT(af);
  if (self != 1)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
                             the question. */
  buf = af + HFIXEDSZ;
  status = ares_expand_name(buf, af, alen, &ms, &len);
  if (status != ARES_SUCCESS)
    return status;
  if (buf + len + QFIXEDSZ > af + alen) {
    free(ms);
    return ARES_EBADRESP;
  }
  buf += len + QFIXEDSZ; /* Allocate addresses and aliases; ancount gives an
                            upper bound for both. */
  addrs = malloc(z2 * sizeof(struct in_addr));
  if (!addrs) {
    free(ms);
    return ARES_ENOMEM;
  }
  aliases = malloc((z2 + 1) * sizeof(char *));
  if (!aliases) {
    free(ms);
    free(addrs);
    return ARES_ENOMEM;
  }
  naddrs = 0;
  rows = 0; /* Examine each answer resource record (RR) in turn. */
  for (need = 0; need < (int)z2;
       need++) { /* Decode the RR up to the data field. */
    status = ares_expand_name(buf, af, alen, &rr_name, &len);
    if (status != ARES_SUCCESS)
      break;
    buf += len;
    if (buf + RRFIXEDSZ > af + alen) {
      free(rr_name);
      status = ARES_EBADRESP;
      break;
    }
    options = DNS_RR_TYPE(buf);
    rr_class = DNS_RR_CLASS(buf);
    rr_len = DNS_RR_LEN(buf);
    buf += RRFIXEDSZ;
    if (rr_class == C_IN && options == T_A &&
        rr_len == sizeof(struct in_addr) && strcasecmp(rr_name, ms) == 0) {
      memcpy(&addrs[naddrs], buf, sizeof(struct in_addr));
      naddrs++;
      status = ARES_SUCCESS;
    }
    if (rr_class == C_IN &&
        options == T_CNAME) { /* Record the RR name as an alias. */
      aliases[rows] = rr_name;
      rows++; /* Decode the RR data and replace the hostname with it. */
      status = ares_expand_name(buf, af, alen, &rr_data, &len);
      if (status != ARES_SUCCESS)
        break;
      free(ms);
      ms = rr_data;
    } else
      free(rr_name);
    buf += rr_len;
    if (buf > af + alen) {
      status = ARES_EBADRESP;
      break;
    }
  }
  if (status == ARES_SUCCESS && naddrs == 0)
    status = ARES_ENODATA;
  if (status == ARES_SUCCESS) { /* We got our answer.  Allocate memory to build
                                   the host entry. */
    aliases[rows] = NULL;
    sections = malloc(sizeof(struct sections));
    if (sections) {
      sections->h_addr_list = malloc((naddrs + 1) * sizeof(char *));
      if (sections->h_addr_list) { /* Fill in the hostent and return
                                      successfully. */
        sections->h_name = ms;
        sections->h_aliases = aliases;
        sections->h_addrtype = AF_INET;
        sections->h_length = sizeof(struct in_addr);
        for (need = 0; need < naddrs; need++)
          sections->h_addr_list[need] = (char *)&addrs[need];
        sections->h_addr_list[naddrs] = NULL;
        *mr = sections;
        return ARES_SUCCESS;
      }
      free(sections);
    }
    status = ARES_ENOMEM;
  }
  for (need = 0; need < rows; need++)
    free(aliases[need]);
  free(aliases);
  free(addrs);
  free(ms);
  return status;
}