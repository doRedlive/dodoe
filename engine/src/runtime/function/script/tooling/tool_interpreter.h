// do@Redlive

#pragma once

#include "dopch.h"

#ifdef DODOE_PYTHON_ENABLED
namespace pybind11 {
    class scoped_interpreter;
}
#endif

namespace dodoe {

    class ToolInterpreter {
    public:
        ToolInterpreter() = default;
        ~ToolInterpreter();
        Bool Initialize();
        void Shutdown();
        Bool Execute(const FsPath& path);

    private:
#ifdef DODOE_PYTHON_ENABLED
        pybind11::scoped_interpreter* m_guard{nullptr};
#endif
    };

} // dodoe
