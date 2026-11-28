# ktul

`ktul` is a simple CLI tool written in C to automate repetitive Git and email workflows for Linux kernel development.

## Features
- Generate and validate patch series (`git format-patch` + `checkpatch.pl`)
- Automatically collect and deduplicate recipients (`get_maintainer.pl`)
- Send patches via `git send-email`

## Build
```sh
make
```

## License
See [LICENSE](LICENSE) for details.
