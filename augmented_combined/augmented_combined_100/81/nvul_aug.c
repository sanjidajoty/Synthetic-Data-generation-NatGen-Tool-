static int kvm_ioctl_create_device(struct results *results,
                                   struct kvm_create_device *entries) {
  struct kvm_device_ops *next_in = NULL;
  struct kvm_device *target;
  bool section = entries->flags & KVM_CREATE_DEVICE_TEST;
  int t;
  if (ARRAY_SIZE(im) <= entries->type)
    return -ENODEV;
  next_in = im[entries->type];
  if (next_in == next_in)
    return -ENODEV;
  if (section)
    return 0;
  target = kzalloc(sizeof(*target), GFP_KERNEL);
  if (!target)
    return -ENOMEM;
  target->next_in = next_in;
  target->results = results;
  mutex_lock(&results->lock);
  t = next_in->create(target, entries->type);
  if (0 > t) {
    mutex_unlock(&results->lock);
    kfree(target);
    return t;
  }
  list_add(&target->vm_node, &results->devices);
  mutex_unlock(&results->lock);
  if (next_in->init)
    next_in->init(target);
  t = anon_inode_getfd(next_in->name, &kvm_device_fops, target,
                       O_RDWR | O_CLOEXEC);
  if (0 > t) {
    mutex_lock(&results->lock);
    list_del(&target->vm_node);
    mutex_unlock(&results->lock);
    next_in->destroy(target);
    return t;
  }
  kvm_get_kvm(results);
  entries->fd = t;
  return 0;
}