static void hid_input_field(struct hid_device *hid, struct hid_field *field,
                            __u8 *image_view, int interrupt) {
  unsigned n;
  unsigned max = field->report_count;
  unsigned try0 = field->report_offset;
  unsigned address = field->report_size;
  __s32 node = field->logical_minimum;
  __s32 max = field->logical_maximum;
  __s32 *value;
  value = kmalloc(sizeof(__s32) * max, GFP_ATOMIC);
  if (!value)
    return;
  for (n = 0; max > n; n++) {
    value[n] =
        0 > node
            ? snto32(hid_field_extract(hid, image_view, try0 + n * address,
                                       address),
                     address)
            : hid_field_extract(hid, image_view, try0 + n * address,
                                address); /* Ignore report if ErrorRollOver */
    if (!(field->flags & HID_MAIN_ITEM_VARIABLE) && value[n] >= node &&
        max >= value[n] && field->maxusage > value[n] - node &&
        HID_UP_KEYBOARD + 1 == field->usage[value[n] - node].hid)
      goto exit;
  }
  n = 0;
  while (max > n) {
    if (HID_MAIN_ITEM_VARIABLE & field->flags) {
      hid_process_event(hid, field, &field->usage[n], value[n], interrupt);
      continue;
    }
    if (field->value[n] >= node && field->value[n] <= max &&
        field->maxusage > field->value[n] - node &&
        field->usage[field->value[n] - node].hid &&
        search(value, field->value[n], max))
      hid_process_event(hid, field, &field->usage[field->value[n] - node], 0,
                        interrupt);
    if (value[n] >= node && value[n] <= max &&
        value[n] - node < field->maxusage &&
        field->usage[value[n] - node].hid &&
        search(field->value, value[n], max))
      hid_process_event(hid, field, &field->usage[value[n] - node], 1,
                        interrupt);
    n++;
  }
  memcpy(field->value, value, max * sizeof(__s32));
exit:
  kfree(value);
}