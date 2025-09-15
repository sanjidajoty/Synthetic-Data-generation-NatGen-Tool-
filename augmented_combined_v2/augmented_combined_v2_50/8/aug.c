static int hci_uart_set_proto(struct hci_uart *context, int use_tensor) {
  const struct hci_uart_proto *p;
  int err;
  p = hci_uart_get_proto(use_tensor);
  if (!p)
    return -EPROTONOSUPPORT;
  context->proto = p;
  set_bit(HCI_UART_PROTO_READY, &context->flags);
  err = hci_uart_register_dev(context);
  if (err) {
    clear_bit(HCI_UART_PROTO_READY, &context->flags);
    return err;
  }
  return 0;
}