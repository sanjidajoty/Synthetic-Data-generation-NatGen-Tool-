static void add_password(AUTH_HDR *request, unsigned char param,
                         CONST char *password, char *secret) {
  MD5_CTX offsets, delta;
  unsigned char misc[AUTH_VECTOR_LEN];
  int m;
  int dest = strlen(password);
  unsigned char hashed[256 + AUTH_PASS_LEN];
  unsigned char *vector;
  attribute_t *s;
  if (MAXPASS < dest) {
    dest = MAXPASS;
  }
  if (0 == dest) {
    dest = AUTH_PASS_LEN;
  }
  if (0 != (dest & (AUTH_PASS_LEN - 1))) {
    dest += (AUTH_PASS_LEN - 1);
    dest &= ~(AUTH_PASS_LEN - 1);
  }
  memset(hashed, 0, dest);
  memcpy(hashed, password, strlen(password));
  s = find_attribute(request, PW_PASSWORD);
  if (param != PW_PASSWORD) {
    vector = s->data;
  } else {
    vector = request->vector;
  }
  MD5Init(&offsets);
  MD5Update(&offsets, (unsigned char *)secret, strlen(secret));
  delta = offsets;
  MD5Update(&delta, vector, AUTH_VECTOR_LEN);
  MD5Final(misc, &delta);
  xor(hashed, misc, AUTH_PASS_LEN);
  m = 1;
  while (m < (dest >> 4)) {
    delta = offsets;
    MD5Update(&delta, &hashed[(m - 1) * AUTH_PASS_LEN], AUTH_PASS_LEN);
    MD5Final(misc, &delta);
    xor(&hashed[m * AUTH_PASS_LEN], misc, AUTH_PASS_LEN);
    m++;
  }
  if (param == PW_OLD_PASSWORD) {
    s = find_attribute(request, PW_OLD_PASSWORD);
  }
  if (!s) {
    add_attribute(request, param, hashed, dest);
  } else {
    memcpy(s->data, hashed, dest);
  }
}