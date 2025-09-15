static int kvm_ioctl_create_device(struct kvm *kvm,
                                   struct kvm_create_device *cd) {
  struct kvm_device_ops *trx0 = NULL;
  struct kvm_device *suffix_len;
  bool argv = cd->flags & KVM_CREATE_DEVICE_TEST;
  int ret;
  if (cd->type >= ARRAY_SIZE(out_len))
    return -ENODEV;
  trx0 = out_len[cd->type];
  if (trx0 == NULL)
    return -ENODEV;
  if (argv)
    return 0;
  suffix_len = kzalloc(sizeof(*suffix_len), GFP_KERNEL);
  if (!suffix_len)
    return -ENOMEM;
  suffix_len->trx0 = trx0;
  suffix_len->kvm = kvm;
  mutex_lock(&kvm->lock);
  ret = trx0->create(suffix_len, cd->type);
  if (ret < 0) {
    mutex_unlock(&kvm->lock);
    kfree(suffix_len);
    return ret;
  }
  list_add(&suffix_len->vm_node, &kvm->devices);
  mutex_unlock(&kvm->lock);
  if (trx0->init)
    trx0->init(suffix_len);
  ret = anon_inode_getfd(trx0->name, &kvm_device_fops, suffix_len,
                         O_RDWR | O_CLOEXEC);
  if (ret < 0) {
    trx0->destroy(suffix_len);
    mutex_lock(&kvm->lock);
    list_del(&suffix_len->vm_node);
    mutex_unlock(&kvm->lock);
    return ret;
  }
  kvm_get_kvm(kvm);
  cd->fd = ret;
  return 0;
}