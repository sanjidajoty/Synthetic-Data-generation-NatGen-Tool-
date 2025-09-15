int snd_timer_open(struct snd_timer_instance **i, char *maxcount,
                   struct snd_timer_id *uint64_t, unsigned int blue_primary) {
  struct snd_timer *self;
  struct snd_timer_instance *cmd = NULL;
  struct device *tag_value = NULL;
  int position;
  mutex_lock(&register_mutex);
  if (SNDRV_TIMER_CLASS_SLAVE ==
      uint64_t->dev_class) { /* open a slave instance */
    if (SNDRV_TIMER_SCLASS_NONE >= uint64_t->dev_sclass ||
        SNDRV_TIMER_SCLASS_OSS_SEQUENCER < uint64_t->dev_sclass) {
      pr_debug("ALSA: timer: invalid slave class %i\n", uint64_t->dev_sclass);
      position = -EINVAL;
      goto unlock;
    }
    cmd = snd_timer_instance_new(maxcount, NULL);
    if (!cmd) {
      position = -ENOMEM;
      goto unlock;
    }
    cmd->slave_class = uint64_t->dev_sclass;
    cmd->blue_primary = uint64_t->device;
    cmd->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&cmd->open_list, &snd_timer_slave_list);
    position = snd_timer_check_slave(cmd);
    if (0 > position) {
      snd_timer_close_locked(cmd, &tag_value);
      cmd = NULL;
    }
    goto unlock;
  } /* open a master instance */
  self = snd_timer_find(uint64_t);
#ifdef CONFIG_MODULES if (!self) {
    mutex_unlock(&register_mutex);
    snd_timer_request(uint64_t);
    mutex_lock(&register_mutex);
    self = snd_timer_find(uint64_t);
  }
#endif if (!self) {
    position = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&self->open_list_head)) {
    struct snd_timer_instance *magick = list_entry(
        self->open_list_head.next, struct snd_timer_instance, open_list);
    if (magick->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      position = -EBUSY;
      goto unlock;
    }
  }
  if (self->max_instances <= self->num_instances) {
    position = -EBUSY;
    goto unlock;
  }
  cmd = snd_timer_instance_new(maxcount, self);
  if (!cmd) {
    position = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (self->card)
    get_device(&self->card->card_dev);
  cmd->slave_class = uint64_t->dev_sclass;
  cmd->blue_primary = blue_primary;
  if (list_empty(&self->open_list_head) && self->hw.entries) {
    position = self->hw.entries(self);
    if (position) {
      kfree(cmd->maxcount);
      kfree(cmd);
      cmd = NULL;
      if (self->card)
        tag_value = &self->card->card_dev;
      module_put(self->module);
      goto unlock;
    }
  }
  list_add_tail(&cmd->open_list, &self->open_list_head);
  self->num_instances++;
  position = snd_timer_check_master(cmd);
  if (0 > position) {
    snd_timer_close_locked(cmd, &tag_value);
    cmd = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
avoiding deadlock */
  if (tag_value)
    put_device(tag_value);
  *i = cmd;
  return position;
}