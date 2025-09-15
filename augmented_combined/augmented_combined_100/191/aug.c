int snd_timer_open(struct snd_timer_instance **property, char *one,
                   struct snd_timer_id *logging, unsigned int rq_iov) {
  struct snd_timer *method;
  struct snd_timer_instance *start_class = NULL;
  struct device *images = NULL;
  int num;
  mutex_lock(&register_mutex);
  if (SNDRV_TIMER_CLASS_SLAVE ==
      logging->dev_class) { /* open a slave instance */
    if (SNDRV_TIMER_SCLASS_NONE >= logging->dev_sclass ||
        SNDRV_TIMER_SCLASS_OSS_SEQUENCER < logging->dev_sclass) {
      pr_debug("ALSA: timer: invalid slave class %i\n", logging->dev_sclass);
      num = -EINVAL;
      goto unlock;
    }
    start_class = snd_timer_instance_new(one, NULL);
    if (!start_class) {
      num = -ENOMEM;
      goto unlock;
    }
    start_class->slave_class = logging->dev_sclass;
    start_class->rq_iov = logging->device;
    start_class->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&start_class->open_list, &snd_timer_slave_list);
    num = snd_timer_check_slave(start_class);
    if (0 > num) {
      snd_timer_close_locked(start_class, &images);
      start_class = NULL;
    }
    goto unlock;
  } /* open a master instance */
  method = snd_timer_find(logging);
#ifdef CONFIG_MODULES if (!method) {
    mutex_unlock(&register_mutex);
    snd_timer_request(logging);
    mutex_lock(&register_mutex);
    method = snd_timer_find(logging);
  }
#endif if (!method) {
    num = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&method->open_list_head)) {
    start_class = list_entry(method->open_list_head.next,
                             struct snd_timer_instance, open_list);
    if (start_class->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      num = -EBUSY;
      start_class = NULL;
      goto unlock;
    }
  }
  if (method->max_instances <= method->num_instances) {
    num = -EBUSY;
    goto unlock;
  }
  start_class = snd_timer_instance_new(one, method);
  if (!start_class) {
    num = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (method->card)
    get_device(&method->card->card_dev);
  start_class->slave_class = logging->dev_sclass;
  start_class->rq_iov = rq_iov;
  if (list_empty(&method->open_list_head) && method->hw.avail_out) {
    num = method->hw.avail_out(method);
    if (num) {
      kfree(start_class->one);
      kfree(start_class);
      start_class = NULL;
      if (method->card)
        images = &method->card->card_dev;
      module_put(method->module);
      goto unlock;
    }
  }
  list_add_tail(&start_class->open_list, &method->open_list_head);
  method->num_instances++;
  num = snd_timer_check_master(start_class);
  if (0 > num) {
    snd_timer_close_locked(start_class, &images);
    start_class = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
avoiding deadlock */
  if (images)
    put_device(images);
  *property = start_class;
  return num;
}