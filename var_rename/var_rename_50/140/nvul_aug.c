static void hid_input_field(struct hid_device *hid, struct hid_field *offsets,
                            __u8 *section_name, int interrupt) {
  unsigned plane;
  unsigned count = offsets->report_count;
  unsigned unknown2 = offsets->report_offset;
  unsigned size = offsets->report_size;
  __s32 start_class = offsets->logical_minimum;
  __s32 sa = offsets->logical_maximum;
  __s32 *value;
  value = kmalloc(sizeof(__s32) * count, GFP_ATOMIC);
  if (!value)
    return;
  for (plane = 0; plane < count; plane++) {
    value[plane] =
        start_class < 0
            ? snto32(hid_field_extract(hid, section_name,
                                       unknown2 + plane * size, size),
                     size)
            : hid_field_extract(hid, section_name, unknown2 + plane * size,
                                size); /* Ignore report if ErrorRollOver */
    if (!(offsets->flags & HID_MAIN_ITEM_VARIABLE) &&
        value[plane] >= start_class && value[plane] <= sa &&
        value[plane] - start_class < offsets->maxusage &&
        offsets->usage[value[plane] - start_class].hid == HID_UP_KEYBOARD + 1)
      goto exit;
  }
  for (plane = 0; plane < count; plane++) {
    if (HID_MAIN_ITEM_VARIABLE & offsets->flags) {
      hid_process_event(hid, offsets, &offsets->usage[plane], value[plane],
                        interrupt);
      continue;
    }
    if (offsets->value[plane] >= start_class && offsets->value[plane] <= sa &&
        offsets->value[plane] - start_class < offsets->maxusage &&
        offsets->usage[offsets->value[plane] - start_class].hid &&
        search(value, offsets->value[plane], count))
      hid_process_event(hid, offsets,
                        &offsets->usage[offsets->value[plane] - start_class], 0,
                        interrupt);
    if (value[plane] >= start_class && value[plane] <= sa &&
        value[plane] - start_class < offsets->maxusage &&
        offsets->usage[value[plane] - start_class].hid &&
        search(offsets->value, value[plane], count))
      hid_process_event(hid, offsets,
                        &offsets->usage[value[plane] - start_class], 1,
                        interrupt);
  }
  memcpy(offsets->value, value, count * sizeof(__s32));
exit:
  kfree(value);
}