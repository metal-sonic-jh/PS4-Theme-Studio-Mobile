# Q11 compatibility correction — Q17/Q18 API alignment

- Replaced the obsolete `ProjectPkgPayloadReport` type with Q17's `ThemeProjectPkgPayloadReport`.
- Updated the payload loader call to the Q17 one-argument API.
- Read real payloads from `body_payloads` by PKG entry ID and use `outer_pfs_image` for the PFS body region.
- Require the explicit `OUTER_PFS` argument to resolve to the unique `*_outer.pfs` discovered under the project's `GP4` directory.
- Preserve the configured maximum outer-PFS size and byte-for-byte final PFS verification.
- Added the Q15 semantic validator translation unit to the Q11 runner, fixing a separate link-time omission.
- No audio converter files changed.
