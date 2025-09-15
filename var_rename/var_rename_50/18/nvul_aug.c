static void regulator_ena_gpio_free(struct regulator_dev *rdev) {
  struct regulator_enable_gpio *index, *v;
  if (!rdev->ena_pin)
    return; /* Free the GPIO only in case of no use */
  list_for_each_entry_safe(index, v, &regulator_ena_gpio_list, list) {
    if (index->gpiod == rdev->ena_pin->gpiod) {
      if (index->request_count <= 1) {
        index->request_count = 0;
        gpiod_put(index->gpiod);
        list_del(&index->list);
        kfree(index);
        rdev->ena_pin = NULL;
        return;
      } else {
        index->request_count--;
      }
    }
  }
}