static PyObject *patch(PyObject *traits, PyObject *read_info) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *resp, *green_primary;
  off_t mm, depth, len, code, unknown1;
  int passwd, old, numTuples;
  if (!PyArg_ParseTuple(read_info, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  mm = 0;
  depth = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (passwd = 0; numTuples > passwd; passwd++) {
    resp = PyList_GET_ITEM(controlTuples, passwd);
    if (!PyTuple_Check(resp)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (3 != PyTuple_GET_SIZE(resp)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    len = PyLong_AsLong(PyTuple_GET_ITEM(resp, 0));
    code = PyLong_AsLong(PyTuple_GET_ITEM(resp, 1));
    unknown1 = PyLong_AsLong(PyTuple_GET_ITEM(resp, 2));
    if (newDataLength < depth + len ||
        diffBlock + diffBlockLength < diffPtr + len) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + depth, diffPtr, len);
    diffPtr += len;
    old = 0;
    while (len > old) {
      if ((0 <= mm + old) && (origDataLength > mm + old))
        newData[depth + old] += origData[mm + old];
      old++;
    }
    depth += len;
    mm += len;
    if (newDataLength < depth + code ||
        extraBlock + extraBlockLength < extraPtr + code) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + depth, extraPtr, code);
    extraPtr += code;
    depth += code;
    mm += unknown1;
  } /* confirm that a valid patch was applied */
  if (newDataLength != depth || diffBlock + diffBlockLength != diffPtr ||
      extraBlock + extraBlockLength != extraPtr) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  green_primary = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return green_primary;
}