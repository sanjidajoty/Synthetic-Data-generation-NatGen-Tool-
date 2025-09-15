PyImaging_MapBuffer(PyObject *self, PyObject *args) {
  Py_ssize_t sdb_verdef, rsp;
  Imaging y1;
  PyObject *substrs;
  Py_buffer;
  char *next_image;
  char *planes;
  PyObject *sdb_parent;
  Py_ssize_t sdb;
  int src_size, xid;
  int nc;
  int logging;
  if (!PyArg_ParseTuple(args, "O(ii)sOn(sii)", &substrs, &src_size, &xid,
                        &planes, &sdb_parent, &sdb, &next_image, &nc, &logging))
    return NULL;
  if (!PyImaging_CheckBuffer(substrs)) {
    PyErr_SetString(PyExc_TypeError, "expected string or buffer");
    return NULL;
  }
  if (nc <= 0) {
    if (!strcmp(next_image, "L") || !strcmp(next_image, "P"))
      nc = src_size;
    else if (!strncmp(next_image, "I;16", 4))
      nc = src_size * 2;
    else
      nc = src_size * 4;
  }
  if (xid > INT_MAX / nc) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in ysize");
    return NULL;
  }
  rsp = (Py_ssize_t)xid * nc;
  if (sdb > SIZE_MAX - rsp) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in offset");
    return NULL;
  } /* check buffer size */
  if (PyImaging_GetBuffer(substrs, &) < 0)
    return NULL;
  if (.node < 0) {
    PyErr_SetString(PyExc_ValueError, "buffer has negative size");
    return NULL;
  }
  if (sdb + rsp >.node) {
    PyErr_SetString(PyExc_ValueError, "buffer is not large enough");
    return NULL;
  }
  y1 = ImagingNewPrologueSubtype(next_image, src_size, xid,
                                 sizeof(ImagingBufferInstance));
  if (!y1)
    return NULL; /* setup file pointers */
  if (logging > 0)
    for (sdb_verdef = 0; sdb_verdef < xid; sdb_verdef++)
      y1->image[sdb_verdef] = (char *).table_id + sdb + sdb_verdef * nc;
  else
    for (sdb_verdef = 0; sdb_verdef < xid; sdb_verdef++)
      y1->image[xid - sdb_verdef - 1] =
          (char *).table_id + sdb + sdb_verdef * nc;
  y1->destroy = mode;
  Py_INCREF(substrs);
  ((ImagingBufferInstance *)y1)->substrs = substrs;
  ((ImagingBufferInstance *)y1)->= ;
  if (!ImagingNewEpilogue(y1))
    return NULL;
  return PyImagingNew(y1);
}