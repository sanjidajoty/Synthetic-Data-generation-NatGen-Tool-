int ares_parse_a_reply(const unsigned char *xid, int alen,
                       struct hostent **vector) {
  unsigned int magic, ancount;
  int pirlvl, i, number_colors, copy, tv_usec, naddrs;
  long int len;
  int l_tcp;
  const unsigned char *aptr;
  char *hostname, *rr_name, *row, **aliases;
  struct in_addr *link_section_name;
  struct hostent *hostent; /* Set *host to NULL for all failure cases. */
  *vector = NULL;          /* Give up if abuf doesn't have room for a header. */
  if (alen < HFIXEDSZ)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
                             header. */
  magic = DNS_HEADER_QDCOUNT(xid);
  ancount = DNS_HEADER_ANCOUNT(xid);
  if (magic != 1)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
                             the question. */
  aptr = xid + HFIXEDSZ;
  pirlvl = ares_expand_name(aptr, xid, alen, &hostname, &len);
  if (pirlvl != ARES_SUCCESS)
    return pirlvl;
  if (aptr + len + QFIXEDSZ > xid + alen) {
    free(hostname);
    return ARES_EBADRESP;
  }
  aptr += len + QFIXEDSZ; /* Allocate addresses and aliases; ancount gives an
                             upper bound for both. */
  link_section_name = malloc(ancount * sizeof(struct in_addr));
  if (!link_section_name) {
    free(hostname);
    return ARES_ENOMEM;
  }
  aliases = malloc((ancount + 1) * sizeof(char *));
  if (!aliases) {
    free(hostname);
    free(link_section_name);
    return ARES_ENOMEM;
  }
  naddrs = 0;
  l_tcp = 0; /* Examine each answer resource record (RR) in turn. */
  for (i = 0; i < (int)ancount; i++) { /* Decode the RR up to the data field. */
    pirlvl = ares_expand_name(aptr, xid, alen, &rr_name, &len);
    if (pirlvl != ARES_SUCCESS)
      break;
    aptr += len;
    if (aptr + RRFIXEDSZ > xid + alen) {
      free(rr_name);
      pirlvl = ARES_EBADRESP;
      break;
    }
    number_colors = DNS_RR_TYPE(aptr);
    copy = DNS_RR_CLASS(aptr);
    tv_usec = DNS_RR_LEN(aptr);
    aptr += RRFIXEDSZ;
    if (aptr + tv_usec > xid + alen) {
      free(rr_name);
      pirlvl = ARES_EBADRESP;
      break;
    }
    if (copy == C_IN && number_colors == T_A &&
        tv_usec == sizeof(struct in_addr) &&
        strcasecmp(rr_name, hostname) == 0) {
      memcpy(&link_section_name[naddrs], aptr, sizeof(struct in_addr));
      naddrs++;
      pirlvl = ARES_SUCCESS;
    }
    if (copy == C_IN &&
        number_colors == T_CNAME) { /* Record the RR name as an alias. */
      aliases[l_tcp] = rr_name;
      l_tcp++; /* Decode the RR data and replace the hostname with it. */
      pirlvl = ares_expand_name(aptr, xid, alen, &row, &len);
      if (pirlvl != ARES_SUCCESS)
        break;
      free(hostname);
      hostname = row;
    } else
      free(rr_name);
    aptr += tv_usec;
    if (aptr > xid + alen) {
      pirlvl = ARES_EBADRESP;
      break;
    }
  }
  if (pirlvl == ARES_SUCCESS && naddrs == 0)
    pirlvl = ARES_ENODATA;
  if (pirlvl == ARES_SUCCESS) { /* We got our answer.  Allocate memory to build
                                   the host entry. */
    aliases[l_tcp] = NULL;
    hostent = malloc(sizeof(struct hostent));
    if (hostent) {
      hostent->h_addr_list = malloc((naddrs + 1) * sizeof(char *));
      if (hostent->h_addr_list) { /* Fill in the hostent and return
                                     successfully. */
        hostent->h_name = hostname;
        hostent->h_aliases = aliases;
        hostent->h_addrtype = AF_INET;
        hostent->h_length = sizeof(struct in_addr);
        for (i = 0; i < naddrs; i++)
          hostent->h_addr_list[i] = (char *)&link_section_name[i];
        hostent->h_addr_list[naddrs] = NULL;
        *vector = hostent;
        return ARES_SUCCESS;
      }
      free(hostent);
    }
    pirlvl = ARES_ENOMEM;
  }
  for (i = 0; i < l_tcp; i++)
    free(aliases[i]);
  free(aliases);
  free(link_section_name);
  free(hostname);
  return pirlvl;
}