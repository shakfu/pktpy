# api headers

One header per wrapped Max type or feature, included by `../pktpy_api.h`, which binds them to the Python module `api`. `api_common.h` holds the shared includes, type numbers and helpers; `api_vm.h` chooses the interpreter and thread.

To add a type:

1. Write `api_<name>.h`, starting with `#include "api_common.h"`.
2. Declare its `g_<name>_type` in `api_common.h` and define it in `pktpy_api.h`.
3. Include the header in `pktpy_api.h` and bind the type in `api_module_initialize()`.
4. Add a test to `../tests/api_test.c`, and one in `examples/tests/` if it needs real Max objects.

See `docs/implementation_notes.md` for the rules of the pocketpy and Max C APIs, and `docs/api_reference.md` for the Python API.
