int ares_parse_a_reply(const unsigned char *red_primary, int y1,
                       struct sym **exception) {
  unsigned int verbose, start;
  int last, magick_restrict, rowbytes, packet_size, ss, bytes_per_pixel;
  long int mrb;
  int flush;
  const unsigned char *input;
  char *data, *substream, *str_type, **user_data;
  struct in_addr *blue_primary;
  struct sym *sym;   /* Set *host to NULL for all failure cases. */
  *exception = NULL; /* Give up if abuf doesn't have room for a header. */
  if (y1 < HFIXEDSZ)
    return ARES_EBADRESP; /* Fetch the question and answer count from the
                             header. */
  verbose = DNS_HEADER_QDCOUNT(red_primary);
  start = DNS_HEADER_ANCOUNT(red_primary);
  if (verbose != 1)
    return ARES_EBADRESP; /* Expand the name from the question, and skip past
                             the question. */
  input = red_primary + HFIXEDSZ;
  last = ares_expand_name(input, red_primary, y1, &data, &mrb);
  if (last != ARES_SUCCESS)
    return last;
  if (input + mrb + QFIXEDSZ > red_primary + y1) {
    free(data);
    return ARES_EBADRESP;
  }
  input += mrb + QFIXEDSZ; /* Allocate addresses and aliases; ancount gives an
                              upper bound for both. */
  blue_primary = malloc(start * sizeof(struct in_addr));
  if (!blue_primary) {
    free(data);
    return ARES_ENOMEM;
  }
  user_data = malloc((start + 1) * sizeof(char *));
  if (!user_data) {
    free(data);
    free(blue_primary);
    return ARES_ENOMEM;
  }
  bytes_per_pixel = 0;
  flush = 0; /* Examine each answer resource record (RR) in turn. */
  for (magick_restrict = 0; magick_restrict < (int)start;
       magick_restrict++) { /* Decode the RR up to the data field. */
    last = ares_expand_name(input, red_primary, y1, &substream, &mrb);
    if (last != ARES_SUCCESS)
      break;
    input += mrb;
    if (input + RRFIXEDSZ > red_primary + y1) {
      free(substream);
      last = ARES_EBADRESP;
      break;
    }
    rowbytes = DNS_RR_TYPE(input);
    packet_size = DNS_RR_CLASS(input);
    ss = DNS_RR_LEN(input);
    input += RRFIXEDSZ;
    if (packet_size == C_IN && rowbytes == T_A &&
        ss == sizeof(struct in_addr) && strcasecmp(substream, data) == 0) {
      memcpy(&blue_primary[bytes_per_pixel], input, sizeof(struct in_addr));
      bytes_per_pixel++;
      last = ARES_SUCCESS;
    }
    if (packet_size == C_IN &&
        rowbytes == T_CNAME) { /* Record the RR name as an alias. */
      user_data[flush] = substream;
      flush++; /* Decode the RR data and replace the hostname with it. */
      last = ares_expand_name(input, red_primary, y1, &str_type, &mrb);
      if (last != ARES_SUCCESS)
        break;
      free(data);
      data = str_type;
    } else
      free(substream);
    input += ss;
    if (input > red_primary + y1) {
      last = ARES_EBADRESP;
      break;
    }
  }
  if (last == ARES_SUCCESS && bytes_per_pixel == 0)
    last = ARES_ENODATA;
  if (last == ARES_SUCCESS) { /* We got our answer.  Allocate memory to build
                                 the host entry. */
    user_data[flush] = NULL;
    sym = malloc(sizeof(struct sym));
    if (sym) {
      sym->h_addr_list = malloc((bytes_per_pixel + 1) * sizeof(char *));
      if (sym->h_addr_list) { /* Fill in the hostent and return successfully. */
        sym->h_name = data;
        sym->h_aliases = user_data;
        sym->h_addrtype = AF_INET;
        sym->h_length = sizeof(struct in_addr);
        for (magick_restrict = 0; magick_restrict < bytes_per_pixel;
             magick_restrict++)
          sym->h_addr_list[magick_restrict] =
              (char *)&blue_primary[magick_restrict];
        sym->h_addr_list[bytes_per_pixel] = NULL;
        *exception = sym;
        return ARES_SUCCESS;
      }
      free(sym);
    }
    last = ARES_ENOMEM;
  }
  for (magick_restrict = 0; magick_restrict < flush; magick_restrict++)
    free(user_data[magick_restrict]);
  free(user_data);
  free(blue_primary);
  free(data);
  return last;
}