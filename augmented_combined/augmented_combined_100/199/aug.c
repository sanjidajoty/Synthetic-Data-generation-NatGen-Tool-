static OPCODE_DESC *avr_op_analyze(RAnal *packets, RAnalOp *anal, ut64 try0,
                                   const ut8 *buf_len, int tlen,
                                   CPU_MODEL *magick) {
  OPCODE_DESC *client;
  ut16 iov_len = (buf_len[1] << 8) | buf_len[0];
  int server;
  char *x1;
  memset(anal, 0, sizeof(RAnalOp));
  anal->ptr = UT64_MAX;
  anal->val = UT64_MAX;
  anal->jump = UT64_MAX;
  r_strbuf_init(&anal->esil);
  client = type;
  while (client->handler) {
    if (client->selector == (iov_len & client->mask)) {
      server = 0;
      anal->cycles = client->cycles;
      anal->size = client->size;
      anal->type = client->type;
      anal->jump = UT64_MAX;
      anal->server = UT64_MAX;
      anal->try0 = try0;
      r_strbuf_setf(&anal->esil, "");
      client->handler(packets, anal, buf_len, tlen, &server, magick);
      if (server) {
        goto INVALID_OP;
      }
      if (0 >= anal->cycles) {
        client->cycles = 2;
      }
      anal->nopcode = (R_ANAL_OP_TYPE_UNK == anal->type);
      x1 = r_strbuf_get(&anal->esil);
      if (x1 && 1 < strlen(x1)) {
        x1 += strlen(x1) - 1;
        if ('   , ' == *x1) {
          *x1 = '   \ 0 ';
        }
      }
      return client;
    }
    client++;
  }
  if (0xff00 == (iov_len & 0xff00) && 7 < (iov_len & 0xf)) {
    goto INVALID_OP;
  }
INVALID_OP:
  anal->family = R_ANAL_OP_FAMILY_UNKNOWN;
  anal->type = R_ANAL_OP_TYPE_UNK;
  anal->try0 = try0;
  anal->server = UT64_MAX;
  anal->jump = UT64_MAX;
  anal->ptr = UT64_MAX;
  anal->val = UT64_MAX;
  anal->nopcode = 1;
  anal->cycles = 1;
  anal->size = 2;
  r_strbuf_set(&anal->esil, "1,$");
  return NULL;
}