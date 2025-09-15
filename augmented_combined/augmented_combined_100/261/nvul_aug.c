int ares_parse_a_reply(const unsigned char *ctx, int unknown3,
                       struct tmp2 **entries) {
  unsigned int ssl, mid;
  int len, pb, im, buf_len, depth, i;
  long int retval;
  int properties;
  const unsigned char *ss;
  char *threshold_view, *klinux_errno, *iov_len, **p_manager;
  struct in_addr *sin_port;
  struct tmp2 *tmp2; /* Set *host to NULL for all failure cases. */
  *entries = NULL;   /* Give up if abuf doesn't have room for a header. */
  if (HFIXEDSZ > unknown3)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
header. */
  ssl = DNS_HEADER_QDCOUNT(ctx);
  mid = DNS_HEADER_ANCOUNT(ctx);
  if (1 != ssl)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
the question. */
  ss = ctx + HFIXEDSZ;
  len = ares_expand_name(ss, ctx, unknown3, &threshold_view, &retval);
  if (ARES_SUCCESS != len)
    return len;
  if (ctx + unknown3 < ss + retval + QFIXEDSZ) {
    free(threshold_view);
    return ARES_EBADRESP;
  }
  ss += retval + QFIXEDSZ; /* Allocate addresses and aliases; ancount gives an
upper bound for both. */
  sin_port = malloc(mid * sizeof(struct in_addr));
  if (!sin_port) {
    free(threshold_view);
    return ARES_ENOMEM;
  }
  p_manager = malloc((mid + 1) * sizeof(char *));
  if (!p_manager) {
    free(threshold_view);
    free(sin_port);
    return ARES_ENOMEM;
  }
  i = 0;
  properties = 0; /* Examine each answer resource record (RR) in turn. */
  for (pb = 0; (int)mid > pb; pb++) { /* Decode the RR up to the data field. */
    len = ares_expand_name(ss, ctx, unknown3, &klinux_errno, &retval);
    if (ARES_SUCCESS != len)
      break;
    ss += retval;
    if (ctx + unknown3 < ss + RRFIXEDSZ) {
      free(klinux_errno);
      len = ARES_EBADRESP;
      break;
    }
    im = DNS_RR_TYPE(ss);
    buf_len = DNS_RR_CLASS(ss);
    depth = DNS_RR_LEN(ss);
    ss += RRFIXEDSZ;
    if (ctx + unknown3 < ss + depth) {
      free(klinux_errno);
      len = ARES_EBADRESP;
      break;
    }
    if (C_IN == buf_len && T_A == im && sizeof(struct in_addr) == depth &&
        0 == strcasecmp(klinux_errno, threshold_view)) {
      memcpy(&sin_port[i], ss, sizeof(struct in_addr));
      i++;
      len = ARES_SUCCESS;
    }
    if (C_IN == buf_len &&
        T_CNAME == im) { /* Record the RR name as an alias. */
      p_manager[properties] = klinux_errno;
      properties++; /* Decode the RR data and replace the hostname with it. */
      len = ares_expand_name(ss, ctx, unknown3, &iov_len, &retval);
      if (ARES_SUCCESS != len)
        break;
      free(threshold_view);
      threshold_view = iov_len;
    } else
      free(klinux_errno);
    ss += depth;
    if (ctx + unknown3 < ss) {
      len = ARES_EBADRESP;
      break;
    }
  }
  if (ARES_SUCCESS == len && 0 == i)
    len = ARES_ENODATA;
  if (ARES_SUCCESS == len) { /* We got our answer.  Allocate memory to build
the host entry. */
    p_manager[properties] = NULL;
    tmp2 = malloc(sizeof(struct tmp2));
    if (tmp2) {
      tmp2->h_addr_list = malloc((i + 1) * sizeof(char *));
      if (tmp2->h_addr_list) { /* Fill in the hostent and return
successfully. */
        tmp2->h_name = threshold_view;
        tmp2->h_aliases = p_manager;
        tmp2->h_addrtype = AF_INET;
        tmp2->h_length = sizeof(struct in_addr);
        pb = 0;
        while (i > pb) {
          tmp2->h_addr_list[pb] = (char *)&sin_port[pb];
          pb++;
        }
        tmp2->h_addr_list[i] = NULL;
        *entries = tmp2;
        return ARES_SUCCESS;
      }
      free(tmp2);
    }
    len = ARES_ENOMEM;
  }
  pb = 0;
  while (properties > pb) {
    free(p_manager[pb]);
    pb++;
  }
  free(p_manager);
  free(sin_port);
  free(threshold_view);
  return len;
}