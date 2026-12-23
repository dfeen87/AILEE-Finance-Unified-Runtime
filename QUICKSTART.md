# AILEE Finance Unified Runtime — Quick Start

This guide builds and runs a minimal, non-executing advisory example. It does
not connect to a broker, submit orders, or establish production readiness.

## Prerequisites

- Git
- CMake 3.15 or newer
- A C++20 compiler and standard library
- POSIX shell and `make` for the optional dependency setup

## Build the native library

```bash
git clone https://github.com/dfeen87/AILEE-Finance-Unified-Runtime.git
cd AILEE-Finance-Unified-Runtime
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
```

The default CMake build does not enable optional REST/WebSocket integrations.
To build the regression suite as well:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DAILLE_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

## Run a non-executing example

Save this as `advisory.cpp` in the repository root:

```cpp
#include "aille.hpp"
#include <iostream>

int main() {
    AILLE::AILLEEngine engine;
    const AILLE::ModelSignal signals[] = {
        {0.05f, 0.85f, 0},
        {0.03f, 0.72f, 1},
    };
    const auto decision = engine.makeDecision(signals, 2);

    std::cout << "status=" << decision.status
              << " execution_authorized="
              << (decision.execution_authorized == 1) << '\n';
}
```

Compile and run it against the built library:

```bash
c++ -std=c++20 -I. advisory.cpp build/libaille.a -pthread -o advisory
./advisory
```

The result is advisory. `DECISION_VALID` alone is not permission to execute;
this example has no governance binding and does not submit an order. Mathematical
or advisory evidence does not grant execution authority.

## Python development dependencies

The core Python package has no third-party runtime dependencies and declares
Python 3.8 or newer. The complete development/simulation dependency bundle
currently requires Python 3.11 or newer. Install it without modifying the
system Python environment:

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install --requirement requirements.txt
```

For a selected interpreter or an existing environment, use its executable
directly, for example `make deps PYTHON=python3.12` to create the default
`.venv`, or `make deps VENV_PYTHON=/path/to/venv/bin/python` to install into an
existing environment. `make deps` never uses `--break-system-packages`.

## Optional REST and WebSocket examples

`make deps` downloads the declared headers into `external/` and installs Python
development/simulation dependencies in `.venv`. It does not configure
authentication or authorize external network exposure. The REST, WebSocket,
dashboard, and gateway examples default to loopback; explicitly binding to a
non-loopback address requires operator-managed authentication, TLS termination,
network isolation, and firewall controls.

```bash
make deps
make rest_api_server
```

Review [REST API boundaries](docs/api/REST_API.md) before exposing any service.
Never use a live brokerage account or execute real financial transactions as
part of this quick start.

## Synthetic scenario charts

The batch scenario runner (`PYTHONPATH=. python scripts/run_all_scenarios.py`)
writes CSV/JSON data and self-contained SVG charts to `data/` and `plots/`.
The renderer uses the Python standard library rather than Matplotlib/Pillow.
The report generator links new SVG outputs; historical PNG reports are preserved.

## Further reading

- [CMake SDK and installed plugin guide](docs/api/plugin_guide.md)
- [REST API request and network contracts](docs/api/REST_API.md)
- [Phase I remediation record](docs/analysis/validation/FOUNDATIONAL_REMEDIATION_PHASE_I.md)
- [README and project limitations](README.md)
