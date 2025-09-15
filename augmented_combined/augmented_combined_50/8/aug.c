static int hci_uart_set_proto(struct hci_uart *ref, int id) {
  const struct hci_uart_proto *p;
  int err;
  p = hci_uart_get_proto(id);
  if (!p)
    return -EPROTONOSUPPORT;
  ref->proto = p;
  set_bit(HCI_UART_PROTO_READY, &ref->flags);
  err = hci_uart_register_dev(ref);
  if (err) {
    clear_bit(HCI_UART_PROTO_READY, &ref->flags);
    return err;
  }
  return 0;
}