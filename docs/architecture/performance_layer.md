# Performance-layer research proposal

## Status

This document records proposed acceleration concepts; they are **not
implemented public interfaces** in the current repository. The source tree does
not provide `PerformanceLayer`, `IPCChannelConfig`, `IPCSignalEnvelope`,
`evaluateConsensusVector`, or hardware-target manifest APIs. Do not copy the
examples or rely on them as available SDK functionality.

No FPGA/ASIC kernels, kernel-bypass transport, shared-memory ring, SIMD
consensus API, or performance benchmark is established by this document.
Nanosecond and microsecond statements in other historical performance reports
are not current verified results or deployment guarantees.

## Proposed concepts only

- **Signal transport descriptors:** a future advisory-only envelope could carry
  model signals with sequence and timestamp metadata. No IPC implementation is
  supplied here.
- **Consensus acceleration:** a future vector summary could help evaluate
  signals before the canonical governance path. It must not replace the
  canonical engine or authorize execution.
- **Hardware manifests:** future FPGA/ASIC research could describe
  advisory-only risk-scoring kernels. No synthesis-ready kernel or hardware
  validation is provided.

Any implementation requires a separately reviewed public contract, security
and platform analysis, reproducible benchmark evidence, and regression tests.
