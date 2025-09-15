static PyObject *patch(PyObject *scene, PyObject *old_bit_depth) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *tile_width, *__user;
  off_t tid, idx, buff, uid, debug;
  int tail, dest, numTuples;
  if (!PyArg_ParseTuple(old_bit_depth, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  tid = 0;
  idx = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (tail = 0; tail < numTuples; tail++) {
    tile_width = PyList_GET_ITEM(controlTuples, tail);
    if (!PyTuple_Check(tile_width)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (PyTuple_GET_SIZE(tile_width) != 3) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    buff = PyLong_AsLong(PyTuple_GET_ITEM(tile_width, 0));
    uid = PyLong_AsLong(PyTuple_GET_ITEM(tile_width, 1));
    debug = PyLong_AsLong(PyTuple_GET_ITEM(tile_width, 2));
    if (idx + buff > newDataLength ||
        diffPtr + buff > diffBlock + diffBlockLength ||
        extraPtr + uid > extraBlock + extraBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + idx, diffPtr, buff);
    diffPtr += buff;
    for (dest = 0; dest < buff; dest++)
      if ((tid + dest >= 0) && (tid + dest < origDataLength))
        newData[idx + dest] += origData[tid + dest];
    idx += buff;
    tid += buff;
    memcpy(newData + idx, extraPtr, uid);
    extraPtr += uid;
    idx += uid;
    tid += debug;
  } /* confirm that a valid patch was applied */
  if (idx != newDataLength || diffPtr != diffBlock + diffBlockLength ||
      extraPtr != extraBlock + extraBlockLength) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  __user = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return __user;
}