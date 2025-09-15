R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *sdb_verdef, ut64 data, ut64 tv_sec) {
  ut32 white_point = 0;
  ut64 host_call, repeat = 0;
  RBinJavaLineNumberAttribute *rq_nvec;
  RBinJavaAttrInfo *y1 = r_bin_java_default_attr_new(sdb_verdef, data, tv_sec);
  if (!y1) {
    return NULL;
  }
  repeat += 6;
  y1->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  y1->info.ses.minlen = R_BIN_JAVA_USHORT(sdb_verdef, repeat);
  repeat += 2;
  y1->info.ses.tiff = r_list_newf(free);
  ut32 rc = y1->info.ses.minlen;
  RList *std = y1->info.ses.tiff;
  if (data < rc) {
    free(y1);
    return NULL;
  }
  white_point = 0;
  while (rc > white_point) {
    host_call = tv_sec + repeat;
    rq_nvec = R_NEW0(RBinJavaLineNumberAttribute);
    if (!rq_nvec) {
      break;
    }
    rq_nvec->start_pc = R_BIN_JAVA_USHORT(sdb_verdef, repeat);
    repeat += 2;
    rq_nvec->line_number = R_BIN_JAVA_USHORT(sdb_verdef, repeat);
    repeat += 2;
    rq_nvec->file_offset = host_call;
    rq_nvec->size = 4;
    r_list_append(std, rq_nvec);
    white_point++;
  }
  y1->size = repeat;
  return y1;
}