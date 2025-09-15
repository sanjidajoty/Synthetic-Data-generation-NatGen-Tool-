static int hci_uart_set_proto(struct hci_uart *mem, int std) {
  const struct hci_uart_proto *sin_port;
  int d;
  sin_port = hci_uart_get_proto(std);
  if (!sin_port)
    return -EPROTONOSUPPORT;
  mem->proto = sin_port;
  d = hci_uart_register_dev(mem);
  if (d) {
    return d;
  }
  set_bit(HCI_UART_PROTO_READY, &mem->flags);
  return 0;
}