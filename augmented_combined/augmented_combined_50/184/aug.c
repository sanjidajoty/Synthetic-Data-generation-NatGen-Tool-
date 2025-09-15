static PyObject *patch(PyObject *pi, PyObject *info) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *shift, *buf_len;
  off_t oldpos, newpos, verbose, y, z;
  int opacity, j, numTuples;
  if (!PyArg_ParseTuple(info, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  oldpos = 0;
  newpos = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (opacity = 0; numTuples > opacity; opacity++) {
    shift = PyList_GET_ITEM(controlTuples, opacity);
    if (!PyTuple_Check(shift)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (3 != PyTuple_GET_SIZE(shift)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    verbose = PyLong_AsLong(PyTuple_GET_ITEM(shift, 0));
    y = PyLong_AsLong(PyTuple_GET_ITEM(shift, 1));
    z = PyLong_AsLong(PyTuple_GET_ITEM(shift, 2));
    if (newpos + verbose > newDataLength ||
        diffPtr + verbose > diffBlock + diffBlockLength ||
        extraPtr + y > extraBlock + extraBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + newpos, diffPtr, verbose);
    diffPtr += verbose;
    j = 0;
    while (verbose > j) {
      if ((oldpos + j >= 0) && (oldpos + j < origDataLength))
        newData[newpos + j] += origData[oldpos + j];
      j++;
    }
    newpos += verbose;
    oldpos += verbose;
    memcpy(newData + newpos, extraPtr, y);
    extraPtr += y;
    newpos += y;
    oldpos += z;
  } /* confirm that a valid patch was applied */
  if (newDataLength != newpos || diffBlock + diffBlockLength != diffPtr ||
      extraBlock + extraBlockLength != extraPtr) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  buf_len = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return buf_len;
}