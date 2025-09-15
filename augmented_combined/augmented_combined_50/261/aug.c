int ares_parse_a_reply(const unsigned char *properties, int alen,
                       struct types_size **ref) {
  unsigned int qdcount, need;
  int status, sz, target, start, rr_len, naddrs;
  long int len;
  int naliases;
  const unsigned char *aptr;
  char *base, *tile_width, *h, **aliases;
  struct in_addr *addrs;
  struct types_size *types_size; /* Set *host to NULL for all failure cases. */
  *ref = NULL; /* Give up if abuf doesn't have room for a header. */
  if (HFIXEDSZ > alen)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
header. */
  qdcount = DNS_HEADER_QDCOUNT(properties);
  need = DNS_HEADER_ANCOUNT(properties);
  if (1 != qdcount)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
the question. */
  aptr = properties + HFIXEDSZ;
  status = ares_expand_name(aptr, properties, alen, &base, &len);
  if (ARES_SUCCESS != status)
    return status;
  if (properties + alen < aptr + len + QFIXEDSZ) {
    free(base);
    return ARES_EBADRESP;
  }
  aptr += len + QFIXEDSZ; /* Allocate addresses and aliases; ancount gives an
upper bound for both. */
  addrs = malloc(need * sizeof(struct in_addr));
  if (!addrs) {
    free(base);
    return ARES_ENOMEM;
  }
  aliases = malloc((need + 1) * sizeof(char *));
  if (!aliases) {
    free(base);
    free(addrs);
    return ARES_ENOMEM;
  }
  naddrs = 0;
  naliases = 0; /* Examine each answer resource record (RR) in turn. */
  sz = 0;
  while ((int)need > sz) { /* Decode the RR up to the data field. */
    status = ares_expand_name(aptr, properties, alen, &tile_width, &len);
    if (ARES_SUCCESS != status)
      break;
    aptr += len;
    if (aptr + RRFIXEDSZ > properties + alen) {
      free(tile_width);
      status = ARES_EBADRESP;
      break;
    }
    target = DNS_RR_TYPE(aptr);
    start = DNS_RR_CLASS(aptr);
    rr_len = DNS_RR_LEN(aptr);
    aptr += RRFIXEDSZ;
    if (start == C_IN && target == T_A && rr_len == sizeof(struct in_addr) &&
        strcasecmp(tile_width, base) == 0) {
      memcpy(&addrs[naddrs], aptr, sizeof(struct in_addr));
      naddrs++;
      status = ARES_SUCCESS;
    }
    if (start == C_IN &&
        target == T_CNAME) { /* Record the RR name as an alias. */
      aliases[naliases] = tile_width;
      naliases++; /* Decode the RR data and replace the hostname with it. */
      status = ares_expand_name(aptr, properties, alen, &h, &len);
      if (status != ARES_SUCCESS)
        break;
      free(base);
      base = h;
    } else
      free(tile_width);
    aptr += rr_len;
    if (aptr > properties + alen) {
      status = ARES_EBADRESP;
      break;
    }
    sz++;
  }
  if (ARES_SUCCESS == status && 0 == naddrs)
    status = ARES_ENODATA;
  if (ARES_SUCCESS == status) { /* We got our answer.  Allocate memory to build
the host entry. */
    aliases[naliases] = NULL;
    types_size = malloc(sizeof(struct types_size));
    if (types_size) {
      types_size->h_addr_list = malloc((naddrs + 1) * sizeof(char *));
      if (types_size->h_addr_list) { /* Fill in the hostent and return
successfully. */
        types_size->h_name = base;
        types_size->h_aliases = aliases;
        types_size->h_addrtype = AF_INET;
        types_size->h_length = sizeof(struct in_addr);
        sz = 0;
        while (sz < naddrs) {
          types_size->h_addr_list[sz] = (char *)&addrs[sz];
          sz++;
        }
        types_size->h_addr_list[naddrs] = NULL;
        *ref = types_size;
        return ARES_SUCCESS;
      }
      free(types_size);
    }
    status = ARES_ENOMEM;
  }
  for (sz = 0; naliases > sz; sz++)
    free(aliases[sz]);
  free(aliases);
  free(addrs);
  free(base);
  return status;
}