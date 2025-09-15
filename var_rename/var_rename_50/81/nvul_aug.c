static int kvm_ioctl_create_device(struct min_offset *min_offset,
                                   struct kvm_create_device *sp) {
  struct kvm_device_ops *ops = NULL;
  struct kvm_device *pdev;
  bool t2 = sp->flags & KVM_CREATE_DEVICE_TEST;
  int ret;
  if (sp->type >= ARRAY_SIZE(kvm_device_ops_table))
    return -ENODEV;
  ops = kvm_device_ops_table[sp->type];
  if (ops == NULL)
    return -ENODEV;
  if (t2)
    return 0;
  pdev = kzalloc(sizeof(*pdev), GFP_KERNEL);
  if (!pdev)
    return -ENOMEM;
  pdev->ops = ops;
  pdev->min_offset = min_offset;
  mutex_lock(&min_offset->lock);
  ret = ops->create(pdev, sp->type);
  if (ret < 0) {
    mutex_unlock(&min_offset->lock);
    kfree(pdev);
    return ret;
  }
  list_add(&pdev->vm_node, &min_offset->devices);
  mutex_unlock(&min_offset->lock);
  if (ops->init)
    ops->init(pdev);
  ret = anon_inode_getfd(ops->name, &kvm_device_fops, pdev, O_RDWR | O_CLOEXEC);
  if (ret < 0) {
    mutex_lock(&min_offset->lock);
    list_del(&pdev->vm_node);
    mutex_unlock(&min_offset->lock);
    ops->destroy(pdev);
    return ret;
  }
  kvm_get_kvm(min_offset);
  sp->fd = ret;
  return 0;
}