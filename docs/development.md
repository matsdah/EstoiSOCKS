# Developing EstoiSOCKS

**English** | [Español](desarrollo.md)

## Building and testing

The unit tests need the [check](https://libcheck.github.io/check/) library:

```sh
sudo apt install build-essential pkg-config check
make                # builds bin/socks5d and bin/client (optimized, with symbols: -O2 -g)
make test           # builds and runs the unit tests (24 suites)
make SAN=1          # builds with ASan and UBSan (run make clean first)
make CFLAGS="-g -O0"  # builds without optimization, for gdb (run make clean first)
make check-headers  # checks that every header compiles on its own
make stubs          # lists anything left to implement
make clean          # removes build output
```

Run the integration tests after `make`, with the server stopped. `socks_test.sh` also needs `python3`
and, for one case, `curl`; if the system allows `unshare -rn --mount`, it runs isolated with its own DNS.
`signals_test.sh` needs `nc`, `curl` and `python3`; `mng_test.sh` needs `nc`, `python3` and `cc`;
`mng_proto_test.sh` needs `nc`.

```sh
test/integration/mng_test.sh                   # the client: subcommands and exit codes
test/integration/mng_proto_test.sh             # the administration protocol, directly with nc
test/integration/mng_addr_test.sh              # the server refuses a wildcard -L
test/integration/socks_test.sh                 # SOCKS protocol and 500 simultaneous clients
test/integration/signals_test.sh               # shutdown with Ctrl+C / SIGTERM
make clean && make SAN=1 && test/integration/socks_test.sh            # with ASan and UBSan
SOCKS_TEST_WRAPPER="valgrind --error-exitcode=99 --leak-check=full --track-fds=yes" \
    test/integration/socks_test.sh                                      # under valgrind
```

Each script shows which cases pass or fail and ends with a summary.

## Publishing a release

1. Set the version in `src/shared/include/app_version.h` and write the notes in
   `.github/releases/vX.Y.Z.md`.
2. Once that is on `main` and CI passes, push the tag: `git tag vX.Y.Z && git push origin vX.Y.Z`.

The workflow builds the package on Ubuntu 22.04, runs the SOCKS and administration tests against it and
publishes the release. It fails if the tag and the version differ.

## Repository layout

The documents, code comments and commits are in Spanish.

| Path | Contents |
|------|----------|
| `docs/decisiones.md` | Design decisions and open points. |
| `docs/pruebas-de-carga.md` | Load tests: method and results. |
| `docs/contratos.md` | Contracts between modules: read it before changing code. |
| `docs/protocolo-mng.txt` | Specification of the administration protocol (SOCKS5-ADMIN). |
| `docs/usage.md`, `docs/development.md` | User and developer guides. In Spanish: `docs/uso.md`, `docs/desarrollo.md`. |
| `src/<layer>/include/`, `src/<layer>/src/` | Headers and sources of each layer. |
| `src/lib/` | Base libraries provided by the course. |
| `src/shared/` | What the server and the client share. |
| `src/server/` | Proxy and administration server. |
| `src/client/` | Administration client. |
| `test/unit/` | Unit tests. |
| `test/integration/` | Integration tests. |
| `test/stress/` | Load tests: JMeter plans, an environment built on network namespaces (`netns.sh`) and sampling (`observe.sh`). |
| `catedra/ejemplo/` | Course example (`main.c`, `socks5nio.c`), kept for reference; it is not compiled. |
| `Makefile` | Project build. |
| `.github/workflows/ci.yml` | Continuous integration: builds and runs the unit and integration tests, also with sanitizers. |
| `.github/workflows/release.yml` | Builds, tests and publishes the Linux package when a `vX.Y.Z` tag is pushed. |
| `LICENSE` | License (MIT) for the group's code. |

## Third-party code

The following files were provided by the course staff (Juan F. Codagnone). Each one says so in its header
(`Origen: cátedra`). They entered the repository in the first commit (`6f21e9a`) with the group's first
changes already applied, so the history does not contain the original version:

- In `src/lib/`: `buffer`, `netutils`, `parser`, `parser_utils`, `selector`, `stm` and `tests.h`; in
  `test/unit/`, their `*_test.c` files. The group modified `buffer.h`, `parser.c`, `parser_utils.c`,
  `selector` and `stm` (see `docs/contratos.md`, §10, and `docs/decisiones.md`, §7), and moved all of
  `src/lib/` to the group's style.
- `src/server/src/args.c` and `src/server/include/args.h` (command-line parsing).
- `catedra/ejemplo/main.c`, `catedra/ejemplo/socks5nio.c`.
