static void regulator_ena_gpio_free(struct regulator_dev *port) {
  struct regulator_enable_gpio *packets, *n;
  if (!port->ena_pin)
    return;
  list_for_each_entry_safe(packets, n, &regulator_ena_gpio_list, list) {
    if (port->ena_pin->gpiod == packets->gpiod) {
      if (packets->request_count > 1) {
        packets->request_count--;
      } else {
        packets->request_count = 0;
        gpiod_put(packets->gpiod);
        list_del(&packets->list);
        kfree(packets);
      }
    }
  }
}