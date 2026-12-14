# mle-core-mlert API pages

This branch holds the GitHub Pages site of the mle-core-mlert public API: an HTML reference and Unix manual pages. The runtime, rehearsal and inventor flavors are documented together, with their differences called out where they occur. Don't edit the generated files. To generate them again, with a checkout of the `master` branch:

```sh
doxygen/generate.sh /path/to/mle-core-mlert
```

- `doxygen/Doxyfile` lists the headers and definitions.
- `doxygen/flavor-filter.py` makes every branch of the flavor conditionals visible to Doxygen, and marks what only some flavors declare.
- `doxygen/flavors.dox` describes the other differences, class by class.
- `doxygen/overview.md` is the front page, and `doxygen/mle-core-mlert.3` the same overview as a manual page. Keep them in step.

The pages were generated with Doxygen 1.9.8.
