// Force-included into the recompiled code on Windows (see CMakeLists.txt).
//
// generate_exception_handlers emits SEH wrappers that call GetExceptionCode()
// and GetExceptionInformation(), and the generated code of ReXGlue v0.12.0
// (as of v0.10.0) does not include <excpt.h>, which declares them.
#pragma once

#if defined(_WIN32)
#include <excpt.h>
#endif
