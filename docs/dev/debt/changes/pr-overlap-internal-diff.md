# TechnicalDebt

## add Functional

- [PR overlap](../../tools/pr_overlap.py) takes the functions a pull request edits from the function context in the hunk headers of git's diff. A `diff` attribute that gives `.cpp` files a driver with `xfuncname` changes that context, so the shared functions it reports for a pull request that conflicts with `main` depend on the local git configuration.
