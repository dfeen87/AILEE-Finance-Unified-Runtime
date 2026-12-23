# Native audit access

`AILLE::AuditLogger` serializes append, persistence, integrity verification, and
report-generation operations. Durable journal records include schema version
and explicit `execution_authorized` evidence; schema-0 historical records
remain unknown rather than being interpreted as authorized.

## Concurrent reads

Use `getAuditTrailSnapshot()` when reading records concurrently with appends. It
returns a synchronized copy with a stable lifetime:

```cpp
const auto records = logger.getAuditTrailSnapshot();
for (const auto& record : records) {
    // Inspect this snapshot while other threads continue appending.
}
```

`getAuditTrail()` is retained for source and ABI compatibility, but returns an
unsynchronized borrowed reference to the logger's mutable vector. Do not retain
it across append operations or access it concurrently with mutation; vector
growth can invalidate references and iterators. Migrate concurrent consumers to
`getAuditTrailSnapshot()`. The old getter is not deprecated with a compiler
attribute to avoid breaking downstream `-Werror` builds.

The logger itself must outlive all readers and writers. Destroying it
concurrently with an operation is not supported.

## Persistence boundary

On Unix-like systems, `AuditLogger(filename)` requires the native durable
journal and throws if it cannot be opened or verified. Native durable audit
persistence is not implemented on Windows: `open()` fails there, and the
filename constructor throws rather than silently falling back to memory.
Default construction is in-memory and must not be presented as durable audit.
