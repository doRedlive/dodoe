// do@Redlive

#pragma once

#include "dopch.h"

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings.h"

namespace dodoe::py_bindings {

    void RegisterUI(py::module_& m);

}

#endif // DODOE_PYTHON_ENABLED
