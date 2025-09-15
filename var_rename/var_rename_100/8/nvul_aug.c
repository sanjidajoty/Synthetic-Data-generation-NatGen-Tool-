static int hci_uart_set_proto(struct hci_uart *shift, int e) {
  const struct hci_uart_proto *resp_buftype;
  int message;
  resp_buftype = hci_uart_get_proto(e);
  if (!resp_buftype)
    return -EPROTONOSUPPORT;
  shift->proto = resp_buftype;
  message = hci_uart_register_dev(shift);
  if (message) {
    return message;
  }
  set_bit(HCI_UART_PROTO_READY, &shift->flags);
  return 0;
}