static void hid_input_field(struct hid_device *tag_value,
                            struct hid_field *__user, __u8 *mod, int si) {
  unsigned n;
  unsigned unpack_streams = __user->report_count;
  unsigned offset = __user->report_offset;
  unsigned size = __user->report_size;
  __s32 min = __user->logical_minimum;
  __s32 max = __user->logical_maximum;
  __s32 *sc;
  sc = kmalloc(sizeof(__s32) * unpack_streams, GFP_ATOMIC);
  if (!sc)
    return;
  for (n = 0; n < unpack_streams; n++) {
    sc[n] =
        min < 0
            ? snto32(hid_field_extract(tag_value, mod, offset + n * size, size),
                     size)
            : hid_field_extract(tag_value, mod, offset + n * size,
                                size); /* Ignore report if ErrorRollOver */
    if (!(__user->flags & HID_MAIN_ITEM_VARIABLE) && sc[n] >= min &&
        sc[n] <= max &&
        __user->usage[sc[n] - min].tag_value == HID_UP_KEYBOARD + 1)
      goto exit;
  }
  for (n = 0; n < unpack_streams; n++) {
    if (HID_MAIN_ITEM_VARIABLE & __user->flags) {
      hid_process_event(tag_value, __user, &__user->usage[n], sc[n], si);
      continue;
    }
    if (__user->sc[n] >= min && __user->sc[n] <= max &&
        __user->usage[__user->sc[n] - min].tag_value &&
        search(sc, __user->sc[n], unpack_streams))
      hid_process_event(tag_value, __user, &__user->usage[__user->sc[n] - min],
                        0, si);
    if (sc[n] >= min && sc[n] <= max && __user->usage[sc[n] - min].tag_value &&
        search(__user->sc, sc[n], unpack_streams))
      hid_process_event(tag_value, __user, &__user->usage[sc[n] - min], 1, si);
  }
  memcpy(__user->sc, sc, unpack_streams * sizeof(__s32));
exit:
  kfree(sc);
}