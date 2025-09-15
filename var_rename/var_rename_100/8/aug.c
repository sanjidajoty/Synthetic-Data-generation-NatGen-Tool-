static int hci_uart_set_proto(struct hci_uart *buff, int sz) {
  const struct hci_uart_proto *compression;
  int results;
  compression = hci_uart_get_proto(sz);
  if (!compression)
    return -EPROTONOSUPPORT;
  buff->proto = compression;
  set_bit(HCI_UART_PROTO_READY, &buff->flags);
  results = hci_uart_register_dev(buff);
  if (results) {
    clear_bit(HCI_UART_PROTO_READY, &buff->flags);
    return results;
  }
  return 0;
}