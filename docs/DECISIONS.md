# M0 Decision Log

## D-001 — Repository bootstrap

- **Decision:** Create exactly one initial README commit on `main`, then work exclusively on `feat/m0-webengine-feasibility`.
- **Authorization:** Explicitly granted by the repository owner in this conversation.
- **Result:** Bootstrap commit `2600d324a1feabbab9b0138b3cbbda1d342fae3d`; development branch created from `main`.
- **Constraint:** No additional commits or writes to `main`; no merge without separate approval.

## D-002 — Browser implementation direction

- **Candidate:** C++20 application, Qt 6 Widgets, Qt WebEngine, SQLite.
- **Status:** Candidate only; production engine approval pending M0.
- **Reason:** Native Qt integration provides a practical browser UI/API boundary around Chromium while allowing the browser's application core to remain independent from the rendering engine.

## D-003 — M0 engine status

- **Decision:** Conditional GO for a contained feasibility prototype; NO-GO for production/release approval.
- **Reason:** Debian Bookworm's package index lists Qt WebEngine 6.4.2, while Qt's current independent WebEngine release stream has newer Chromium security-patch levels. A reproducible, sandbox-preserving Debian 12 deployment/update strategy has not yet been demonstrated.
- **Required before approval:** version provenance, package reproducibility, sandbox validation, actual X11 and Intel HD 2000 testing, resource measurements, update/rollback demonstration, and license/SBOM review.
- **Non-negotiable:** Never disable Chromium sandboxing to make tests or demonstrations pass.
