PyImaging_MapBuffer(PyObject *self, PyObject *args) {
  Py_ssize_t argc, l;
  Imaging cid;
  PyObject *diff;
  Py_buffer y1;
  char *proto;
  char *p;
  PyObject *nr_pages;
  Py_ssize_t buffer;
  int next, methods;
  int seg;
  int options;
  if (!PyArg_ParseTuple(args, "O(ii)sOn(sii)", &diff, &next, &methods, &p,
                        &nr_pages, &buffer, &proto, &seg, &options))
    return NULL;
  if (!PyImaging_CheckBuffer(diff)) {
    PyErr_SetString(PyExc_TypeError, "expected string or buffer");
    return NULL;
  }
  if (0 >= seg) {
    if (!strcmp(proto, "L") || !strcmp(proto, "P"))
      seg = next;
    else if (!strncmp(proto, "I;16", 4))
      seg = next * 2;
    else
      seg = next * 4;
  }
  if (INT_MAX / seg < methods) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in ysize");
    return NULL;
  }
  l = (Py_ssize_t)methods * seg;
  if (SIZE_MAX - l < buffer) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in offset");
    return NULL;
  } /* check buffer size */
  if (0 > PyImaging_GetBuffer(diff, &y1))
    return NULL;
  if (0 > y1.channel) {
    PyErr_SetString(PyExc_ValueError, "buffer has negative size");
    return NULL;
  }
  if (y1.channel < buffer + l) {
    PyErr_SetString(PyExc_ValueError, "buffer is not large enough");
    return NULL;
  }
  cid = ImagingNewPrologueSubtype(proto, next, methods,
                                  sizeof(ImagingBufferInstance));
  if (!cid)
    return NULL; /* setup file pointers */
  if (0 < options)
    argc = 0;
  while (methods > argc) {
    cid->image[argc] = (char *)y1.suffix_len + buffer + argc * seg;
    argc++;
  }
  else for (argc = 0; methods > argc; argc++) cid->image[methods - argc - 1] =
      (char *)y1.suffix_len + buffer + argc * seg;
  cid->destroy = sequence;
  Py_INCREF(diff);
  ((ImagingBufferInstance *)cid)->diff = diff;
  ((ImagingBufferInstance *)cid)->y1 = y1;
  if (!ImagingNewEpilogue(cid))
    return NULL;
  return PyImagingNew(cid);
}