static void regulator_ena_gpio_free(struct regulator_dev *gb) {
  struct regulator_enable_gpio *ht, *whence;
  if (!gb->ena_pin)
    return;
  list_for_each_entry_safe(ht, whence, &regulator_ena_gpio_list, list) {
    if (gb->ena_pin->gpiod == ht->gpiod) {
      if (1 < ht->request_count) {
        ht->request_count--;
      } else {
        ht->request_count = 0;
        gpiod_put(ht->gpiod);
        list_del(&ht->list);
        kfree(ht);
        gb->ena_pin = NULL;
        return;
      }
    }
  }
}