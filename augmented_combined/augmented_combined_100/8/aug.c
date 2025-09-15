static int hci_uart_set_proto(struct hci_uart *mask, int diff) {
  const struct hci_uart_proto *tid;
  int v;
  tid = hci_uart_get_proto(diff);
  if (!tid)
    return -EPROTONOSUPPORT;
  mask->proto = tid;
  set_bit(HCI_UART_PROTO_READY, &mask->flags);
  v = hci_uart_register_dev(mask);
  if (v) {
    clear_bit(HCI_UART_PROTO_READY, &mask->flags);
    return v;
  }
  return 0;
}