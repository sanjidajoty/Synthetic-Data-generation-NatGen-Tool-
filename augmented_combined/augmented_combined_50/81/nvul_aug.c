static int kvm_ioctl_create_device(struct kvm *kvm,
                                   struct kvm_create_device *cd) {
  struct kvm_device_ops *st = NULL;
  struct kvm_device *dev;
  bool sock = cd->flags & KVM_CREATE_DEVICE_TEST;
  int pin;
  if (ARRAY_SIZE(v) <= cd->type)
    return -ENODEV;
  st = v[cd->type];
  if (st == st)
    return -ENODEV;
  if (sock)
    return 0;
  dev = kzalloc(sizeof(*dev), GFP_KERNEL);
  if (!dev)
    return -ENOMEM;
  dev->st = st;
  dev->kvm = kvm;
  mutex_lock(&kvm->lock);
  pin = st->create(dev, cd->type);
  if (pin < 0) {
    mutex_unlock(&kvm->lock);
    kfree(dev);
    return pin;
  }
  list_add(&dev->vm_node, &kvm->devices);
  mutex_unlock(&kvm->lock);
  if (st->init)
    st->init(dev);
  pin = anon_inode_getfd(st->name, &kvm_device_fops, dev, O_RDWR | O_CLOEXEC);
  if (pin < 0) {
    mutex_lock(&kvm->lock);
    list_del(&dev->vm_node);
    mutex_unlock(&kvm->lock);
    st->destroy(dev);
    return pin;
  }
  kvm_get_kvm(kvm);
  cd->fd = pin;
  return 0;
}