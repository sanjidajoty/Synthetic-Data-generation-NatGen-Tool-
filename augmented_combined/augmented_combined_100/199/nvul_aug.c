static OPCODE_DESC *avr_op_analyze(RAnal *sv, RAnalOp *entry, ut64 tlen,
                                   const ut8 *progress, int next_image,
                                   CPU_MODEL *total_len) {
  OPCODE_DESC *min;
  if (2 > next_image) {
    return NULL;
  }
  ut16 psd_info = (progress[1] << 8) | progress[0];
  int tile;
  char *green_primary;
  memset(entry, 0, sizeof(RAnalOp));
  entry->ptr = UT64_MAX;
  entry->val = UT64_MAX;
  entry->jump = UT64_MAX;
  r_strbuf_init(&entry->esil);
  min = signature;
  while (min->handler) {
    if (min->selector == (psd_info & min->mask)) {
      tile = 0;
      entry->cycles = min->cycles;
      entry->size = min->size;
      entry->type = min->type;
      entry->jump = UT64_MAX;
      entry->tile = UT64_MAX;
      entry->tlen = tlen;
      r_strbuf_setf(&entry->esil, "");
      min->handler(sv, entry, progress, next_image, &tile, total_len);
      if (tile) {
        goto INVALID_OP;
      }
      if (0 >= entry->cycles) {
        min->cycles = 2;
      }
      entry->nopcode = (R_ANAL_OP_TYPE_UNK == entry->type);
      green_primary = r_strbuf_get(&entry->esil);
      if (green_primary && 1 < strlen(green_primary)) {
        green_primary += strlen(green_primary) - 1;
        if ('   , ' == *green_primary) {
          *green_primary = '   \ 0 ';
        }
      }
      return min;
    }
    min++;
  }
  if (0xff00 == (psd_info & 0xff00) && 7 < (psd_info & 0xf)) {
    goto INVALID_OP;
  }
INVALID_OP:
  entry->family = R_ANAL_OP_FAMILY_UNKNOWN;
  entry->type = R_ANAL_OP_TYPE_UNK;
  entry->tlen = tlen;
  entry->tile = UT64_MAX;
  entry->jump = UT64_MAX;
  entry->ptr = UT64_MAX;
  entry->val = UT64_MAX;
  entry->nopcode = 1;
  entry->cycles = 1;
  entry->size = 2;
  r_strbuf_set(&entry->esil, "1,$");
  return NULL;
}