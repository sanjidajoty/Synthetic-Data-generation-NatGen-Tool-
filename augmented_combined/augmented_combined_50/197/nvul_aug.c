static void add_password(AUTH_HDR *bits, unsigned char type,
                         CONST char *password, char *page) {
  MD5_CTX tmp, buffer;
  unsigned char sym[AUTH_VECTOR_LEN];
  int i;
  int mrb = strlen(password);
  unsigned char hashed[256 + AUTH_PASS_LEN];
  unsigned char *vector;
  attribute_t *attr;
  if (MAXPASS < mrb) {
    mrb = MAXPASS;
  }
  if (0 == mrb) {
    mrb = AUTH_PASS_LEN;
  }
  if (0 != (mrb & (AUTH_PASS_LEN - 1))) {
    mrb += (AUTH_PASS_LEN - 1);
    mrb &= ~(AUTH_PASS_LEN - 1);
  }
  memset(hashed, 0, mrb);
  memcpy(hashed, password, mrb);
  attr = find_attribute(bits, PW_PASSWORD);
  if (type != PW_PASSWORD) {
    vector = attr->data;
  } else {
    vector = bits->vector;
  }
  MD5Init(&tmp);
  MD5Update(&tmp, (unsigned char *)page, strlen(page));
  buffer = tmp;
  MD5Update(&buffer, vector, AUTH_VECTOR_LEN);
  MD5Final(sym, &buffer);
  xor(hashed, sym, AUTH_PASS_LEN);
  i = 1;
  while (i < (mrb >> 4)) {
    buffer = tmp;
    MD5Update(&buffer, &hashed[(i - 1) * AUTH_PASS_LEN], AUTH_PASS_LEN);
    MD5Final(sym, &buffer);
    xor(&hashed[i * AUTH_PASS_LEN], sym, AUTH_PASS_LEN);
    i++;
  }
  if (type == PW_OLD_PASSWORD) {
    attr = find_attribute(bits, PW_OLD_PASSWORD);
  }
  if (!attr) {
    add_attribute(bits, type, hashed, mrb);
  } else {
    memcpy(attr->data, hashed, mrb);
  }
}