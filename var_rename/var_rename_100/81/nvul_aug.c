static int kvm_ioctl_create_device(struct y1 *y1,
                                   struct kvm_create_device *copy) {
  struct kvm_device_ops *nibble = NULL;
  struct kvm_device *state;
  bool alpha = copy->flags & KVM_CREATE_DEVICE_TEST;
  int np;
  if (copy->type >= ARRAY_SIZE(dexdump))
    return -ENODEV;
  nibble = dexdump[copy->type];
  if (nibble == NULL)
    return -ENODEV;
  if (alpha)
    return 0;
  state = kzalloc(sizeof(*state), GFP_KERNEL);
  if (!state)
    return -ENOMEM;
  state->nibble = nibble;
  state->y1 = y1;
  mutex_lock(&y1->lock);
  np = nibble->create(state, copy->type);
  if (np < 0) {
    mutex_unlock(&y1->lock);
    kfree(state);
    return np;
  }
  list_add(&state->vm_node, &y1->devices);
  mutex_unlock(&y1->lock);
  if (nibble->init)
    nibble->init(state);
  np = anon_inode_getfd(nibble->name, &kvm_device_fops, state,
                        O_RDWR | O_CLOEXEC);
  if (np < 0) {
    mutex_lock(&y1->lock);
    list_del(&state->vm_node);
    mutex_unlock(&y1->lock);
    nibble->destroy(state);
    return np;
  }
  kvm_get_kvm(y1);
  copy->fd = np;
  return 0;
}