# Security Policy

## Supported versions

Security fixes are evaluated against the current default branch. No long-term
support window or maintenance commitment for older releases is currently
defined; consult the release notes for the status of an individual version.

## Reporting a vulnerability

Do not post vulnerability details, credentials, or exploitable reproductions in
a public issue or discussion. If GitHub's **Report a vulnerability** option is
available in this repository's Security tab, use it for private disclosure.
Its availability has not been confirmed for this repository. If it is
unavailable, use the maintainer contact already published in `README.md` only
to request a private reporting channel; do not send sensitive technical
details until a private channel is confirmed.

Please include affected versions/components, impact, and a minimal reproduction
once a private channel is established. Allow maintainers reasonable time to
investigate and coordinate a fix before public disclosure. No response-time,
remediation-time, or coordinated-disclosure guarantee is made.

## Security maintenance boundaries

CI audits declared Python dependencies with `pip-audit`; Dependabot monitors
Python dependencies and GitHub Actions. Current workflows do not provide
comprehensive native C/C++, operating-system package, container-image, or
CodeQL scanning. These checks do not certify the repository or deployments.

This project is an MIT-licensed research and engineering foundation. Passing
tests, dependency checks, or build steps does not establish a secure
production deployment, regulatory compliance, broker safety, or fitness for
live financial activity. Integrators are responsible for independent review,
configuration, threat modeling, and operational security.
