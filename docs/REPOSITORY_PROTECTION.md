# Repository Protection

Recommended settings:

- Public repository with issues enabled and wiki disabled.
- Squash merge only.
- Auto-merge enabled.
- Delete branches after merge.
- GitHub Actions workflow token set to read-only.
- Vulnerability alerts and automated security fixes enabled.
- Main branch protection:
  - Require `validate`.
  - Require one approving review.
  - Dismiss stale reviews.
  - Require conversation resolution.
  - Require linear history.
  - Enforce administrators.
  - Block force pushes and branch deletion.

