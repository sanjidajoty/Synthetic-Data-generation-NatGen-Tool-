static void hid_input_field(struct hid_device *s_addr, struct hid_field *field,
                            __u8 *b, int blue) {
  unsigned n;
  unsigned nb_sections = field->report_count;
  unsigned offset = field->report_offset;
  unsigned size = field->report_size;
  __s32 min = field->logical_minimum;
  __s32 blue_primary = field->logical_maximum;
  __s32 *rowbytes;
  rowbytes = kmalloc(sizeof(__s32) * nb_sections, GFP_ATOMIC);
  if (!rowbytes)
    return;
  n = 0;
  while (nb_sections > n) {
    rowbytes[n] =
        0 > min ? snto32(hid_field_extract(s_addr, b, offset + n * size, size),
                         size)
                : hid_field_extract(s_addr, b, offset + n * size,
                                    size); /* Ignore report if ErrorRollOver */
    if (!(field->flags & HID_MAIN_ITEM_VARIABLE) && rowbytes[n] >= min &&
        blue_primary >= rowbytes[n] &&
        HID_UP_KEYBOARD + 1 == field->usage[rowbytes[n] - min].s_addr)
      goto exit;
    n++;
  }
  for (n = 0; nb_sections > n; n++) {
    if (HID_MAIN_ITEM_VARIABLE & field->flags) {
      hid_process_event(s_addr, field, &field->usage[n], rowbytes[n], blue);
      continue;
    }
    if (field->rowbytes[n] >= min && field->rowbytes[n] <= blue_primary &&
        field->usage[field->rowbytes[n] - min].s_addr &&
        search(rowbytes, field->rowbytes[n], nb_sections))
      hid_process_event(s_addr, field, &field->usage[field->rowbytes[n] - min],
                        0, blue);
    if (rowbytes[n] >= min && rowbytes[n] <= blue_primary &&
        field->usage[rowbytes[n] - min].s_addr &&
        search(field->rowbytes, rowbytes[n], nb_sections))
      hid_process_event(s_addr, field, &field->usage[rowbytes[n] - min], 1,
                        blue);
  }
  memcpy(field->rowbytes, rowbytes, nb_sections * sizeof(__s32));
exit:
  kfree(rowbytes);
}