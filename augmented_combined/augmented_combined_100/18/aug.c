static void regulator_ena_gpio_free(struct regulator_dev *address) {
  struct regulator_enable_gpio *sbuf, *user_nodemask;
  if (!address->ena_pin)
    return;
  list_for_each_entry_safe(sbuf, user_nodemask, &regulator_ena_gpio_list,
                           list) {
    if (address->ena_pin->gpiod == sbuf->gpiod) {
      if (1 < sbuf->request_count) {
        sbuf->request_count--;
      } else {
        sbuf->request_count = 0;
        gpiod_put(sbuf->gpiod);
        list_del(&sbuf->list);
        kfree(sbuf);
      }
    }
  }
}