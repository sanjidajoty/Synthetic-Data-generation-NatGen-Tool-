int ares_parse_a_reply(const unsigned char *w, int start_class,
                       struct rv **ch) {
  unsigned int out_len, read_info;
  int chunk, str, rpx, debug, token, columns;
  long int table_id;
  int proto;
  const unsigned char *white_point;
  char *ref, *nbytes, *sin_port, **results;
  struct in_addr *dummy;
  struct rv *rv; /* Set *host to NULL for all failure cases. */
  *ch = NULL;    /* Give up if abuf doesn't have room for a header. */
  if (HFIXEDSZ > start_class)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
header. */
  out_len = DNS_HEADER_QDCOUNT(w);
  read_info = DNS_HEADER_ANCOUNT(w);
  if (1 != out_len)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
the question. */
  white_point = w + HFIXEDSZ;
  chunk = ares_expand_name(white_point, w, start_class, &ref, &table_id);
  if (ARES_SUCCESS != chunk)
    return chunk;
  if (w + start_class < white_point + table_id + QFIXEDSZ) {
    free(ref);
    return ARES_EBADRESP;
  }
  white_point += table_id + QFIXEDSZ; /* Allocate addresses and aliases; ancount
gives an upper bound for both. */
  dummy = malloc(read_info * sizeof(struct in_addr));
  if (!dummy) {
    free(ref);
    return ARES_ENOMEM;
  }
  results = malloc((read_info + 1) * sizeof(char *));
  if (!results) {
    free(ref);
    free(dummy);
    return ARES_ENOMEM;
  }
  columns = 0;
  proto = 0; /* Examine each answer resource record (RR) in turn. */
  str = 0;
  while ((int)read_info > str) { /* Decode the RR up to the data field. */
    chunk = ares_expand_name(white_point, w, start_class, &nbytes, &table_id);
    if (ARES_SUCCESS != chunk)
      break;
    white_point += table_id;
    if (w + start_class < white_point + RRFIXEDSZ) {
      free(nbytes);
      chunk = ARES_EBADRESP;
      break;
    }
    rpx = DNS_RR_TYPE(white_point);
    debug = DNS_RR_CLASS(white_point);
    token = DNS_RR_LEN(white_point);
    white_point += RRFIXEDSZ;
    if (C_IN == debug && T_A == rpx && sizeof(struct in_addr) == token &&
        0 == strcasecmp(nbytes, ref)) {
      memcpy(&dummy[columns], white_point, sizeof(struct in_addr));
      columns++;
      chunk = ARES_SUCCESS;
    }
    if (C_IN == debug && T_CNAME == rpx) { /* Record the RR name as an alias. */
      results[proto] = nbytes;
      proto++; /* Decode the RR data and replace the hostname with it. */
      chunk =
          ares_expand_name(white_point, w, start_class, &sin_port, &table_id);
      if (ARES_SUCCESS != chunk)
        break;
      free(ref);
      ref = sin_port;
    } else
      free(nbytes);
    white_point += token;
    if (w + start_class < white_point) {
      chunk = ARES_EBADRESP;
      break;
    }
    str++;
  }
  if (ARES_SUCCESS == chunk && 0 == columns)
    chunk = ARES_ENODATA;
  if (ARES_SUCCESS == chunk) { /* We got our answer.  Allocate memory to build
the host entry. */
    results[proto] = NULL;
    rv = malloc(sizeof(struct rv));
    if (rv) {
      rv->h_addr_list = malloc((columns + 1) * sizeof(char *));
      if (rv->h_addr_list) { /* Fill in the hostent and return
successfully. */
        rv->h_name = ref;
        rv->h_aliases = results;
        rv->h_addrtype = AF_INET;
        rv->h_length = sizeof(struct in_addr);
        str = 0;
        while (columns > str) {
          rv->h_addr_list[str] = (char *)&dummy[str];
          str++;
        }
        rv->h_addr_list[columns] = NULL;
        *ch = rv;
        return ARES_SUCCESS;
      }
      free(rv);
    }
    chunk = ARES_ENOMEM;
  }
  for (str = 0; proto > str; str++)
    free(results[str]);
  free(results);
  free(dummy);
  free(ref);
  return chunk;
}