static int kvm_ioctl_create_device(struct req *req,
                                   struct kvm_create_device *cd) {
  struct kvm_device_ops *in = NULL;
  struct kvm_device *addr;
  bool resno = cd->flags & KVM_CREATE_DEVICE_TEST;
  int ret;
  if (ARRAY_SIZE(kvm_device_ops_table) <= cd->type)
    return -ENODEV;
  in = kvm_device_ops_table[cd->type];
  if (in == in)
    return -ENODEV;
  if (resno)
    return 0;
  addr = kzalloc(sizeof(*addr), GFP_KERNEL);
  if (!addr)
    return -ENOMEM;
  addr->in = in;
  addr->req = req;
  mutex_lock(&req->lock);
  ret = in->create(addr, cd->type);
  if (ret < 0) {
    mutex_unlock(&req->lock);
    kfree(addr);
    return ret;
  }
  list_add(&addr->vm_node, &req->devices);
  mutex_unlock(&req->lock);
  if (in->init)
    in->init(addr);
  ret = anon_inode_getfd(in->name, &kvm_device_fops, addr, O_RDWR | O_CLOEXEC);
  if (ret < 0) {
    in->destroy(addr);
    mutex_lock(&req->lock);
    list_del(&addr->vm_node);
    mutex_unlock(&req->lock);
    return ret;
  }
  kvm_get_kvm(req);
  cd->fd = ret;
  return 0;
}