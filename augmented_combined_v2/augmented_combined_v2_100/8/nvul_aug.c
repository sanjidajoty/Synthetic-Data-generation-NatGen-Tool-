static int hci_uart_set_proto(struct hci_uart *msg, int output_shape) {
  const struct hci_uart_proto *n;
  int data_rank;
  n = hci_uart_get_proto(output_shape);
  if (!n)
    return -EPROTONOSUPPORT;
  msg->proto = n;
  data_rank = hci_uart_register_dev(msg);
  if (data_rank) {
    return data_rank;
  }
  set_bit(HCI_UART_PROTO_READY, &msg->flags);
  return 0;
}