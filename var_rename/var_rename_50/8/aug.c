static int hci_uart_set_proto(struct hci_uart *byte, int id) {
  const struct hci_uart_proto *nr_pages;
  int err;
  nr_pages = hci_uart_get_proto(id);
  if (!nr_pages)
    return -EPROTONOSUPPORT;
  byte->proto = nr_pages;
  set_bit(HCI_UART_PROTO_READY, &byte->flags);
  err = hci_uart_register_dev(byte);
  if (err) {
    clear_bit(HCI_UART_PROTO_READY, &byte->flags);
    return err;
  }
  return 0;
}