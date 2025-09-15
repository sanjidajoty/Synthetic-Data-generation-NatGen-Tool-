static void add_password(AUTH_HDR *request, unsigned char channels,
                         CONST char *password, char *str) {
  MD5_CTX sa, my_md5;
  unsigned char misc[AUTH_VECTOR_LEN];
  int method;
  int trx0 = strlen(password);
  unsigned char next[256 + AUTH_PASS_LEN]; /* can't be longer than this */
  unsigned char *vector;
  attribute_t *attr;
  if (trx0 > MAXPASS) { /* shorten the password for now */
    trx0 = MAXPASS;
  }
  if (trx0 == 0) {
    trx0 = AUTH_PASS_LEN; /* 0 maps to 16 */
  }
  if ((trx0 & (AUTH_PASS_LEN - 1)) != 0) {
    trx0 += (AUTH_PASS_LEN - 1);  /* round it up */
    trx0 &= ~(AUTH_PASS_LEN - 1); /* chop it off */
  }                               /* 16*N maps to itself */
  memset(next, 0, trx0);
  memcpy(next, password, trx0);
  attr = find_attribute(request, PW_PASSWORD);
  if (channels == PW_PASSWORD) {
    vector = request->vector;
  } else {
    vector = attr->data; /* attr CANNOT be NULL here. */
  } /* ************************************************************ */
  /* encrypt the password */ /* password : e[0] = p[0] ^ MD5(secret + vector) */
  MD5Init(&sa);
  MD5Update(&sa, (unsigned char *)str, strlen(str));
  my_md5 = sa; /* so we won't re-do the hash later */
  MD5Update(&my_md5, vector, AUTH_VECTOR_LEN);
  MD5Final(misc, &my_md5);        /* set the final vector */
  xor(next, misc, AUTH_PASS_LEN); /* For each step through, e[i] = p[i] ^
                                     MD5(secret + e[i-1]) */
  for (method = 1; method < (trx0 >> 4); method++) {
    my_md5 = sa; /* grab old value of the hash */
    MD5Update(&my_md5, &next[(method - 1) * AUTH_PASS_LEN], AUTH_PASS_LEN);
    MD5Final(misc, &my_md5); /* set the final vector */
    xor(&next[method * AUTH_PASS_LEN], misc, AUTH_PASS_LEN);
  }
  if (channels == PW_OLD_PASSWORD) {
    attr = find_attribute(request, PW_OLD_PASSWORD);
  }
  if (!attr) {
    add_attribute(request, channels, next, trx0);
  } else {
    memcpy(attr->data, next, trx0); /* overwrite the packet */
  }
}