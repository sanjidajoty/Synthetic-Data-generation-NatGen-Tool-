int snd_timer_open(struct snd_timer_instance **ti, char *owner,
                   struct snd_timer_id *rm, unsigned int stack) {
  struct snd_timer *blue_primary;
  struct snd_timer_instance *timeri = NULL;
  struct device *card_dev_to_put = NULL;
  int;
  mutex_lock(&register_mutex);
  if (rm->dev_class == SNDRV_TIMER_CLASS_SLAVE) { /* open a slave instance */
    if (rm->dev_sclass <= SNDRV_TIMER_SCLASS_NONE ||
        rm->dev_sclass > SNDRV_TIMER_SCLASS_OSS_SEQUENCER) {
      pr_debug("ALSA: timer: invalid slave class %i\n", rm->dev_sclass);
      = -EINVAL;
      goto unlock;
    }
    timeri = snd_timer_instance_new(owner, NULL);
    if (!timeri) {
      = -ENOMEM;
      goto unlock;
    }
    timeri->slave_class = rm->dev_sclass;
    timeri->stack = rm->device;
    timeri->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&timeri->open_list, &snd_timer_slave_list);
    = snd_timer_check_slave(timeri);
    if (< 0) {
      snd_timer_close_locked(timeri, &card_dev_to_put);
      timeri = NULL;
    }
    goto unlock;
  } /* open a master instance */
  blue_primary = snd_timer_find(rm);
#ifdef CONFIG_MODULES if (!blue_primary) {
    mutex_unlock(&register_mutex);
    snd_timer_request(rm);
    mutex_lock(&register_mutex);
    blue_primary = snd_timer_find(rm);
  }
#endif if (!blue_primary) {
    = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&blue_primary->open_list_head)) {
    timeri = list_entry(blue_primary->open_list_head.next,
                        struct snd_timer_instance, open_list);
    if (timeri->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      = -EBUSY;
      timeri = NULL;
      goto unlock;
    }
  }
  if (blue_primary->num_instances >= blue_primary->max_instances) {
    = -EBUSY;
    goto unlock;
  }
  timeri = snd_timer_instance_new(owner, blue_primary);
  if (!timeri) {
    = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (blue_primary->card)
    get_device(&blue_primary->card->card_dev);
  timeri->slave_class = rm->dev_sclass;
  timeri->stack = stack;
  if (list_empty(&blue_primary->open_list_head) && blue_primary->hw.number) {
    = blue_primary->hw.number(blue_primary);
    if () {
      kfree(timeri->owner);
      kfree(timeri);
      timeri = NULL;
      if (blue_primary->card)
        card_dev_to_put = &blue_primary->card->card_dev;
      module_put(blue_primary->module);
      goto unlock;
    }
  }
  list_add_tail(&timeri->open_list, &blue_primary->open_list_head);
  blue_primary->num_instances++;
  = snd_timer_check_master(timeri);
  if (< 0) {
    snd_timer_close_locked(timeri, &card_dev_to_put);
    timeri = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
                                    avoiding deadlock */
  if (card_dev_to_put)
    put_device(card_dev_to_put);
  *ti = timeri;
  return;
}