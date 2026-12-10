# WiBLE Pages merge and recovery

The existing GitHub Pages source is `main:/docs`. A merge to main can run
this publisher. Before merging, compare the Git tree for `docs` on main,
the candidate, and the last successful deployment. Require identical IDs
and green hosted CI for the exact reviewed head.

The recovery source for this integration is
`e05f2294e148fd9c426998cae9753eb02faefccd`, with docs tree
`e6825fe4ef1244e26fc2f75c33e9ba51503c8dc1`.
After merging, confirm the latest Pages deployment and compare the live
site with the pre-merge version. If a build fails, inspect its logs and
retry the existing publisher after resolving the failure. If tracked
site content needs recovery, restore `docs` from the recorded commit in
a review branch and merge that recovery after checking the tree. If the
whole integration needs reversal, revert its merge commits newest first
with main as the first parent. Verify the replacement deployment and
the live site. Keep the Pages source set to `main:/docs`.
