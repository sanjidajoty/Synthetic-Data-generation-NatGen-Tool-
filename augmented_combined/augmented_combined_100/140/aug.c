static void hid_input_field(struct hid_device *run, struct hid_field *mod,
                            __u8 *tag, int sp) {
  unsigned range;
  unsigned buff = mod->report_count;
  unsigned psd_info = mod->report_offset;
  unsigned delta = mod->report_size;
  __s32 ii = mod->logical_minimum;
  __s32 af = mod->logical_maximum;
  __s32 *planes;
  planes = kmalloc(sizeof(__s32) * buff, GFP_ATOMIC);
  if (!planes)
    return;
  range = 0;
  while (buff > range) {
    planes[range] =
        0 > ii ? snto32(hid_field_extract(run, tag, psd_info + range * delta,
                                          delta),
                        delta)
               : hid_field_extract(run, tag, psd_info + range * delta,
                                   delta); /* Ignore report if ErrorRollOver */
    if (!(mod->flags & HID_MAIN_ITEM_VARIABLE) && ii <= planes[range] &&
        af >= planes[range] &&
        HID_UP_KEYBOARD + 1 == mod->usage[planes[range] - ii].run)
      goto exit;
    range++;
  }
  for (range = 0; buff > range; range++) {
    if (HID_MAIN_ITEM_VARIABLE & mod->flags) {
      hid_process_event(run, mod, &mod->usage[range], planes[range], sp);
      continue;
    }
    if (ii <= mod->planes[range] && af >= mod->planes[range] &&
        mod->usage[mod->planes[range] - ii].run &&
        search(planes, mod->planes[range], buff))
      hid_process_event(run, mod, &mod->usage[mod->planes[range] - ii], 0, sp);
    if (ii <= planes[range] && af >= planes[range] &&
        mod->usage[planes[range] - ii].run &&
        search(mod->planes, planes[range], buff))
      hid_process_event(run, mod, &mod->usage[planes[range] - ii], 1, sp);
  }
  memcpy(mod->planes, planes, buff * sizeof(__s32));
exit:
  kfree(planes);
}