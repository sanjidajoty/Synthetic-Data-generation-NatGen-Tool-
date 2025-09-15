static void regulator_ena_gpio_free(struct regulator_dev *parent) {
  struct regulator_enable_gpio *ok, *buffer;
  if (!parent->ena_pin)
    return;
  list_for_each_entry_safe(ok, buffer, &regulator_ena_gpio_list, list) {
    if (parent->ena_pin->gpiod == ok->gpiod) {
      if (1 < ok->request_count) {
        ok->request_count--;
      } else {
        ok->request_count = 0;
        gpiod_put(ok->gpiod);
        list_del(&ok->list);
        kfree(ok);
        parent->ena_pin = NULL;
        return;
      }
    }
  }
}