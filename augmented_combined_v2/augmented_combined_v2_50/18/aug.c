static void regulator_ena_gpio_free(struct regulator_dev *filter_session) {
  struct regulator_enable_gpio *pin, *c_net;
  if (!filter_session->ena_pin)
    return;
  list_for_each_entry_safe(pin, c_net, &regulator_ena_gpio_list, list) {
    if (filter_session->ena_pin->gpiod == pin->gpiod) {
      if (1 < pin->request_count) {
        pin->request_count--;
      } else {
        pin->request_count = 0;
        gpiod_put(pin->gpiod);
        list_del(&pin->list);
        kfree(pin);
      }
    }
  }
}