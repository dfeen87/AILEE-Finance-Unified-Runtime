# Version identity and release metadata

## Current published baseline

The latest published source release is **v25.0.2**, published on 2026-12-01
under Git tag `V25.0.2`. The v25.0.1 and v25.0.2 tags, release descriptions,
and release artifacts are historical records and must not be rewritten.

The active source metadata identifies the authorized v26.0.0 release candidate.
The updater metadata deliberately remains `unreleased` with no fallback payload
because no updater artifact is published. Updating this candidate does not
publish a release, create a tag, or establish production readiness.

The maintained consistency test checks the runtime, Python distribution,
CMake package, Docker/package metadata, and public documentation. CMake's
`project()` version is the source for its generated package version files.

## v26.0.0 synchronization inventory

The v26.0.0 candidate synchronizes these active surfaces; verify them together
before publication:

- Python distribution metadata (`setup.py`, `ailee_finance.__version__`) and
  the Python wheel contract tests.
- Native runtime constants (`AILLE_VERSION_*`), gateway version output, and
  other diagnostic/runtime version strings.
- CMake `project()` metadata, generated config-version files, SDK consumer
  requirements, and plugin integration guidance.
- Docker image references, compose configuration, build manifest/release
  package stamping, and any deployment/update metadata.
- Citation metadata, current README/changelog sections, dashboard display,
  configuration examples, and maintained simulation output.
- Version-consistency tests and CI/package verification commands.

Keep the updater channel and payload URL separately explicit; changing the
source version must not imply that an updater artifact exists. Preserve all
previous release tags, descriptions, checksums, and historical documentation.
Do not treat a complete metadata update as release publication: publishing,
tagging, and artifact signing require separate owner authorization.
