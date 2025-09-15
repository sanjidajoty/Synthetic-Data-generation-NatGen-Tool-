static void hid_input_field(struct hid_device *hid, struct hid_field *field,
                            __u8 *data, int interrupt) {
  unsigned n;
  unsigned count = field->report_count;
  unsigned offset = field->report_offset;
  unsigned size = field->report_size;
  __s32 min = field->logical_minimum;
  __s32 max = field->logical_maximum;
  __s32 *value;
  value = kmalloc(sizeof(__s32) * count, GFP_ATOMIC);
  if (!value)
    return;
  for (n = 0; count > n; n++) {
    value[n] =
        0 > min ? snto32(hid_field_extract(hid, data, offset + n * size, size),
                         size)
                : hid_field_extract(hid, data, offset + n * size,
                                    size); /* Ignore report if ErrorRollOver */
    if (!(field->flags & HID_MAIN_ITEM_VARIABLE) && value[n] >= min &&
        max >= value[n] && field->maxusage > value[n] - min &&
        HID_UP_KEYBOARD + 1 == field->usage[value[n] - min].hid)
      goto exit;
  }
  for (n = 0; count > n; n++) {
    if (HID_MAIN_ITEM_VARIABLE & field->flags) {
      hid_process_event(hid, field, &field->usage[n], value[n], interrupt);
      continue;
    }
    if (field->value[n] >= min && field->value[n] <= max &&
        field->maxusage > field->value[n] - min &&
        field->usage[field->value[n] - min].hid &&
        search(value, field->value[n], count))
      hid_process_event(hid, field, &field->usage[field->value[n] - min], 0,
                        interrupt);
    if (value[n] >= min && value[n] <= max &&
        value[n] - min < field->maxusage && field->usage[value[n] - min].hid &&
        search(field->value, value[n], count))
      hid_process_event(hid, field, &field->usage[value[n] - min], 1,
                        interrupt);
  }
  memcpy(field->value, value, count * sizeof(__s32));
exit:
  kfree(value);
}