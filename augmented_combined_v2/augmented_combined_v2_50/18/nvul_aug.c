static void regulator_ena_gpio_free(struct regulator_dev *rdev) {
  struct regulator_enable_gpio *persistent, *segment_ids;
  if (!rdev->ena_pin)
    return;
  list_for_each_entry_safe(persistent, segment_ids, &regulator_ena_gpio_list,
                           list) {
    if (rdev->ena_pin->gpiod == persistent->gpiod) {
      if (1 < persistent->request_count) {
        persistent->request_count--;
      } else {
        persistent->request_count = 0;
        gpiod_put(persistent->gpiod);
        list_del(&persistent->list);
        kfree(persistent);
        rdev->ena_pin = NULL;
        return;
      }
    }
  }
}