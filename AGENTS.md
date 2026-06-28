# Bee Thing Firmware Agents

Before changing firmware architecture, sensor modules, transports, runtime
configuration, or documentation for contributors, read [CONTRIBUTING.md](CONTRIBUTING.md).

Keep the README focused on public project overview, build commands, and runtime
configuration. Keep contributor rules and design principles in CONTRIBUTING.md.

## Open Source Publishing

This repository is intended to be published as an open-source firmware project.
Treat every tracked file and every commit on `main` as public.

- Keep `main` clean, reviewed, and releasable. Do not publish WIP commits, debug dumps, temporary notes, or local experiments.
- Never commit real scale tokens, WiFi credentials, SIM APNs, SIM PINs, private endpoints, provisioning files, compiled firmware artifacts, or local cache files.
- Use placeholder values in examples and documentation.
- Before publishing, tagging, or pushing to a public remote, run the quality checks and a secret scan.
- Prefer a squashed, readable history for public releases.
