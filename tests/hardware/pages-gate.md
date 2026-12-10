# WiBLE Pages merge gate

The current GitHub Pages source is the legacy `main:/docs` publisher.
A branch workflow cannot disable that publisher. Before merging into main,
obtain owner authorization for the source change. Set the Pages source to
GitHub Actions, confirm the `github-pages` environment allows only main and
requires an authorized reviewer, and leave `PAGES_MANUAL_PUBLICATION` unset.
Verify the Pages API reports `build_type: workflow` and record the last
successful deployment revision. Confirm hosted CI on the candidate head
before merging. Check Pages deployment history again after merge.

The proposed workflow starts only by manual dispatch on main. It also requires
`PAGES_MANUAL_PUBLICATION=enabled` and uses the `github-pages` environment.
Set the variable, dispatch, and approve the deployment only in an authorized
publication window. Keep the last deployed source revision for recovery.
