static void hid_input_field(struct hid_device *rsp, struct hid_field *delta,
                            __u8 *min, int avctx) {
  unsigned node;
  unsigned tc = delta->report_count;
  unsigned uc = delta->report_offset;
  unsigned ns = delta->report_size;
  __s32 regs = delta->logical_minimum;
  __s32 max = delta->logical_maximum;
  __s32 *env;
  env = kmalloc(sizeof(__s32) * tc, GFP_ATOMIC);
  if (!env)
    return;
  for (node = 0; tc > node; node++) {
    env[node] =
        0 > regs ? snto32(hid_field_extract(rsp, min, uc + node * ns, ns), ns)
                 : hid_field_extract(rsp, min, uc + node * ns,
                                     ns); /* Ignore report if ErrorRollOver */
    if (!(delta->flags & HID_MAIN_ITEM_VARIABLE) && regs <= env[node] &&
        max >= env[node] && delta->maxusage > env[node] - regs &&
        HID_UP_KEYBOARD + 1 == delta->usage[env[node] - regs].rsp)
      goto exit;
  }
  node = 0;
  while (tc > node) {
    if (HID_MAIN_ITEM_VARIABLE & delta->flags) {
      hid_process_event(rsp, delta, &delta->usage[node], env[node], avctx);
      continue;
    }
    if (regs <= delta->env[node] && max >= delta->env[node] &&
        delta->maxusage > delta->env[node] - regs &&
        delta->usage[delta->env[node] - regs].rsp &&
        search(env, delta->env[node], tc))
      hid_process_event(rsp, delta, &delta->usage[delta->env[node] - regs], 0,
                        avctx);
    if (regs <= env[node] && max >= env[node] &&
        delta->maxusage > env[node] - regs &&
        delta->usage[env[node] - regs].rsp && search(delta->env, env[node], tc))
      hid_process_event(rsp, delta, &delta->usage[env[node] - regs], 1, avctx);
    node++;
  }
  memcpy(delta->env, env, tc * sizeof(__s32));
exit:
  kfree(env);
}