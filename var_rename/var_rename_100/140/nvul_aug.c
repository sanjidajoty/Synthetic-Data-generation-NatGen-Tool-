static void hid_input_field(struct hid_device *link_section_name,
                            struct hid_field *delta, __u8 *last, int plane) {
  unsigned section_name;
  unsigned depth = delta->report_count;
  unsigned ci = delta->report_offset;
  unsigned width = delta->report_size;
  __s32 x = delta->logical_minimum;
  __s32 sg = delta->logical_maximum;
  __s32 *port;
  port = kmalloc(sizeof(__s32) * depth, GFP_ATOMIC);
  if (!port)
    return;
  for (section_name = 0; section_name < depth; section_name++) {
    port[section_name] =
        x < 0 ? snto32(hid_field_extract(link_section_name, last,
                                         ci + section_name * width, width),
                       width)
              : hid_field_extract(link_section_name, last,
                                  ci + section_name * width,
                                  width); /* Ignore report if ErrorRollOver */
    if (!(delta->flags & HID_MAIN_ITEM_VARIABLE) && port[section_name] >= x &&
        port[section_name] <= sg && port[section_name] - x < delta->maxusage &&
        delta->usage[port[section_name] - x].link_section_name ==
            HID_UP_KEYBOARD + 1)
      goto exit;
  }
  for (section_name = 0; section_name < depth; section_name++) {
    if (HID_MAIN_ITEM_VARIABLE & delta->flags) {
      hid_process_event(link_section_name, delta, &delta->usage[section_name],
                        port[section_name], plane);
      continue;
    }
    if (delta->port[section_name] >= x && delta->port[section_name] <= sg &&
        delta->port[section_name] - x < delta->maxusage &&
        delta->usage[delta->port[section_name] - x].link_section_name &&
        search(port, delta->port[section_name], depth))
      hid_process_event(link_section_name, delta,
                        &delta->usage[delta->port[section_name] - x], 0, plane);
    if (port[section_name] >= x && port[section_name] <= sg &&
        port[section_name] - x < delta->maxusage &&
        delta->usage[port[section_name] - x].link_section_name &&
        search(delta->port, port[section_name], depth))
      hid_process_event(link_section_name, delta,
                        &delta->usage[port[section_name] - x], 1, plane);
  }
  memcpy(delta->port, port, depth * sizeof(__s32));
exit:
  kfree(port);
}