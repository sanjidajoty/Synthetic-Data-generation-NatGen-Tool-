int ares_parse_a_reply(const unsigned char *tmp, int substream,
                       struct addr **nibble) {
  unsigned int vma, quantum_type;
  int resp_buftype, str_start, map, f, verdef, end;
  long int top;
  int max_value;
  const unsigned char *runes;
  char *sb, *min, *key, **context;
  struct in_addr *pb;
  struct addr *addr; /* Set *host to NULL for all failure cases. */
  *nibble = NULL;    /* Give up if abuf doesn't have room for a header. */
  if (substream < HFIXEDSZ)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
                             header. */
  vma = DNS_HEADER_QDCOUNT(tmp);
  quantum_type = DNS_HEADER_ANCOUNT(tmp);
  if (vma != 1)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
                             the question. */
  runes = tmp + HFIXEDSZ;
  resp_buftype = ares_expand_name(runes, tmp, substream, &sb, &top);
  if (resp_buftype != ARES_SUCCESS)
    return resp_buftype;
  if (runes + top + QFIXEDSZ > tmp + substream) {
    free(sb);
    return ARES_EBADRESP;
  }
  runes += top + QFIXEDSZ; /* Allocate addresses and aliases; ancount gives an
                              upper bound for both. */
  pb = malloc(quantum_type * sizeof(struct in_addr));
  if (!pb) {
    free(sb);
    return ARES_ENOMEM;
  }
  context = malloc((quantum_type + 1) * sizeof(char *));
  if (!context) {
    free(sb);
    free(pb);
    return ARES_ENOMEM;
  }
  end = 0;
  max_value = 0; /* Examine each answer resource record (RR) in turn. */
  for (str_start = 0; str_start < (int)quantum_type;
       str_start++) { /* Decode the RR up to the data field. */
    resp_buftype = ares_expand_name(runes, tmp, substream, &min, &top);
    if (resp_buftype != ARES_SUCCESS)
      break;
    runes += top;
    if (runes + RRFIXEDSZ > tmp + substream) {
      free(min);
      resp_buftype = ARES_EBADRESP;
      break;
    }
    map = DNS_RR_TYPE(runes);
    f = DNS_RR_CLASS(runes);
    verdef = DNS_RR_LEN(runes);
    runes += RRFIXEDSZ;
    if (runes + verdef > tmp + substream) {
      free(min);
      resp_buftype = ARES_EBADRESP;
      break;
    }
    if (f == C_IN && map == T_A && verdef == sizeof(struct in_addr) &&
        strcasecmp(min, sb) == 0) {
      memcpy(&pb[end], runes, sizeof(struct in_addr));
      end++;
      resp_buftype = ARES_SUCCESS;
    }
    if (f == C_IN && map == T_CNAME) { /* Record the RR name as an alias. */
      context[max_value] = min;
      max_value++; /* Decode the RR data and replace the hostname with it. */
      resp_buftype = ares_expand_name(runes, tmp, substream, &key, &top);
      if (resp_buftype != ARES_SUCCESS)
        break;
      free(sb);
      sb = key;
    } else
      free(min);
    runes += verdef;
    if (runes > tmp + substream) {
      resp_buftype = ARES_EBADRESP;
      break;
    }
  }
  if (resp_buftype == ARES_SUCCESS && end == 0)
    resp_buftype = ARES_ENODATA;
  if (resp_buftype == ARES_SUCCESS) { /* We got our answer.  Allocate memory to
                                         build the host entry. */
    context[max_value] = NULL;
    addr = malloc(sizeof(struct addr));
    if (addr) {
      addr->h_addr_list = malloc((end + 1) * sizeof(char *));
      if (addr->h_addr_list) { /* Fill in the hostent and return successfully.
                                */
        addr->h_name = sb;
        addr->h_aliases = context;
        addr->h_addrtype = AF_INET;
        addr->h_length = sizeof(struct in_addr);
        for (str_start = 0; str_start < end; str_start++)
          addr->h_addr_list[str_start] = (char *)&pb[str_start];
        addr->h_addr_list[end] = NULL;
        *nibble = addr;
        return ARES_SUCCESS;
      }
      free(addr);
    }
    resp_buftype = ARES_ENOMEM;
  }
  for (str_start = 0; str_start < max_value; str_start++)
    free(context[str_start]);
  free(context);
  free(pb);
  free(sb);
  return resp_buftype;
}