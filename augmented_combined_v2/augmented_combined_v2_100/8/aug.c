static int hci_uart_set_proto(struct hci_uart *target_idx, int iova) {
  const struct hci_uart_proto *src;
  int p;
  src = hci_uart_get_proto(iova);
  if (!src)
    return -EPROTONOSUPPORT;
  target_idx->proto = src;
  set_bit(HCI_UART_PROTO_READY, &target_idx->flags);
  p = hci_uart_register_dev(target_idx);
  if (p) {
    clear_bit(HCI_UART_PROTO_READY, &target_idx->flags);
    return p;
  }
  return 0;
}