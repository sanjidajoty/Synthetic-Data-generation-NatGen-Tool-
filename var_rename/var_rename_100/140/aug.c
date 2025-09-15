static void hid_input_field(struct hid_device *si, struct hid_field *m,
                            __u8 *env, int out_len) {
  unsigned ci;
  unsigned tmp = m->report_count;
  unsigned status = m->report_offset;
  unsigned e = m->report_size;
  __s32 client = m->logical_minimum;
  __s32 rest = m->logical_maximum;
  __s32 *rqst;
  rqst = kmalloc(sizeof(__s32) * tmp, GFP_ATOMIC);
  if (!rqst)
    return;
  for (ci = 0; ci < tmp; ci++) {
    rqst[ci] = client < 0
                   ? snto32(hid_field_extract(si, env, status + ci * e, e), e)
                   : hid_field_extract(si, env, status + ci * e,
                                       e); /* Ignore report if ErrorRollOver */
    if (!(m->flags & HID_MAIN_ITEM_VARIABLE) && rqst[ci] >= client &&
        rqst[ci] <= rest &&
        m->usage[rqst[ci] - client].si == HID_UP_KEYBOARD + 1)
      goto exit;
  }
  for (ci = 0; ci < tmp; ci++) {
    if (HID_MAIN_ITEM_VARIABLE & m->flags) {
      hid_process_event(si, m, &m->usage[ci], rqst[ci], out_len);
      continue;
    }
    if (m->rqst[ci] >= client && m->rqst[ci] <= rest &&
        m->usage[m->rqst[ci] - client].si && search(rqst, m->rqst[ci], tmp))
      hid_process_event(si, m, &m->usage[m->rqst[ci] - client], 0, out_len);
    if (rqst[ci] >= client && rqst[ci] <= rest &&
        m->usage[rqst[ci] - client].si && search(m->rqst, rqst[ci], tmp))
      hid_process_event(si, m, &m->usage[rqst[ci] - client], 1, out_len);
  }
  memcpy(m->rqst, rqst, tmp * sizeof(__s32));
exit:
  kfree(rqst);
}