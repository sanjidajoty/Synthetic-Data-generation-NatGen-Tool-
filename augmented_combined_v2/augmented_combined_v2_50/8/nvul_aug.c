static int hci_uart_set_proto(struct hci_uart *hu, int handle) {
  const struct hci_uart_proto *p;
  int data_size;
  p = hci_uart_get_proto(handle);
  if (!p)
    return -EPROTONOSUPPORT;
  hu->proto = p;
  data_size = hci_uart_register_dev(hu);
  if (data_size) {
    return data_size;
  }
  set_bit(HCI_UART_PROTO_READY, &hu->flags);
  return 0;
}