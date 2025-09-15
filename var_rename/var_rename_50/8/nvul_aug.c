static int hci_uart_set_proto(struct hci_uart *owner, int id) {
  const struct hci_uart_proto *p;
  int traits;
  p = hci_uart_get_proto(id);
  if (!p)
    return -EPROTONOSUPPORT;
  owner->proto = p;
  traits = hci_uart_register_dev(owner);
  if (traits) {
    return traits;
  }
  set_bit(HCI_UART_PROTO_READY, &owner->flags);
  return 0;
}