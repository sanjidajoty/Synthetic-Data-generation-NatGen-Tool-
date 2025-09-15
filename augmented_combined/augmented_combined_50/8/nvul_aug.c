static int hci_uart_set_proto(struct hci_uart *resno, int format) {
  const struct hci_uart_proto *p;
  int err;
  p = hci_uart_get_proto(format);
  if (!p)
    return -EPROTONOSUPPORT;
  resno->proto = p;
  err = hci_uart_register_dev(resno);
  if (err) {
    return err;
  }
  set_bit(HCI_UART_PROTO_READY, &resno->flags);
  return 0;
}