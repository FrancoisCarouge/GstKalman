# Contributing

Human contributors: this file. AI coding agents: see [AGENTS.md](https://github.com/FrancoisCarouge/GstKalman/blob/master/AGENTS.md).

Thank you for taking the time to contribute!

## Code of Conduct

This project and everyone participating in it is governed by the [Code of Conduct](https://github.com/FrancoisCarouge/GstKalman/blob/master/CODE_OF_CONDUCT.md). By participating, you are expected to uphold this code. Please report unacceptable behavior to francois.carouge@gmail.com.

## Reporting Bugs

Please fill out [the bug template](https://github.com/FrancoisCarouge/GstKalman/issues/new/choose), the information it asks for helps us resolve issues faster.

## Requesting Features

Please fill out [the feature template](https://github.com/FrancoisCarouge/GstKalman/issues/new/choose), the information it asks for helps us provide features faster.

## Security Policy

Please review [the security policy](https://github.com/FrancoisCarouge/GstKalman/security/policy), the process helps us better serve the community.

## Pre-commit Hooks

This repository uses [pre-commit](https://pre-commit.com) to catch formatting and linting issues before they reach a commit. The same hooks run in CI on every pull request, via the `Pre-commit` workflow, but installing them locally catches issues before you push.

```shell
pip install pre-commit
pipx install cmakefmt
pre-commit install
```

Once installed, the hooks run automatically on `git commit`. To run them against the whole repository at any time:

```shell
pre-commit run --all-files
```

See [.pre-commit-config.yaml](https://github.com/FrancoisCarouge/GstKalman/blob/master/.pre-commit-config.yaml) for the exact hook set and versions. The `cmakefmt` hook uses the release installed on your computer: keep it current with `pipx upgrade cmakefmt`.
