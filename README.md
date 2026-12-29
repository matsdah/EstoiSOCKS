# EstoiSOCKS

[![CI](https://github.com/matsdah/EstoiSOCKS/actions/workflows/ci.yml/badge.svg)](https://github.com/matsdah/EstoiSOCKS/actions/workflows/ci.yml)

**English** | [Español](README.es.md)

A non-blocking **SOCKSv5** proxy server in C, with user authentication and its own administration protocol to change settings and read metrics without a restart.

Final project for the Communication Protocols course at [ITBA](https://www.itba.edu.ar/) (Buenos Aires), second semester of 2026.

## Features

- **SOCKSv5** (RFC 1928) with username and password (RFC 1929), over IPv4, IPv6 and domain names.
- **Non-blocking I/O** with `epoll`. DNS lookups run in separate threads, so they never stall open connections.
- **Live administration:** users, settings and metrics from the included client.
- **Access log** and graceful shutdown with `Ctrl+C`.

Only the `CONNECT` command is supported: there is no `BIND`, `UDP ASSOCIATE` or GSSAPI. Users and settings are kept in memory and are lost when the server stops.

## Tested under load

| Test | Result |
|---|---|
| One hour with 500 long-lived tunnels and 50 short ones per second | 178,522 tunnels, 0 errors, no leaks |
| 50 clients that never read | The proxy peaked at 4.3 MiB |
| 64 slow DNS lookups in flight | No delay for tunnels already open |

The method, conditions and limits of each measurement are in the [load tests](docs/pruebas-de-carga.md) document (in Spanish).

## Quick start

You need Linux (or WSL), `gcc` and `make`:

```sh
make
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secret
./bin/socks5d -u alice:password
```

Then, from another terminal:

```sh
curl -x socks5h://alice:password@127.0.0.1:1080 http://example.org
```

> The programs print their help and messages in Spanish. The options are described in English below.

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

## Usage

### Server

The server is `bin/socks5d`.

```sh
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secret
./bin/socks5d -u alice:password
```

| Option | Meaning | Default |
|--------|---------|---------|
| `-l <addr>` | SOCKS proxy address | `::` (IPv4 and IPv6) |
| `-p <port>` | SOCKS proxy port | `1080` |
| `-L <addr>` | Administration address: a specific IP, not `0.0.0.0` or `::` | `127.0.0.1` |
| `-P <port>` | Administration port | `8080` |
| `-u <user>:<pass>` | Proxy user (up to 10) | – |
| `-h`, `-v` | Help and version | – |

The administrator credentials come from `SOCKS5_ADMIN_USER` and `SOCKS5_ADMIN_PASS`, not from the
command line, where `ps` would show them. The server does not start without them.

The administration protocol is not encrypted. Keep it on `127.0.0.1` and use an SSH tunnel for remote
access.

To stop the server, press `Ctrl+C` (`SIGINT`) or send `SIGTERM`:

- **Once:** it stops accepting clients and waits for open connections to finish. With none open, it exits right away.
- **Twice:** it exits immediately.

### Examples

With the server running in another terminal:

```sh
curl -x socks5h://alice:password@127.0.0.1:1080 http://example.org
curl -x socks5://alice:password@127.0.0.1:1080 http://example.org    # curl resolves the name and gives the proxy an IP
curl -x socks5h://alice:wrong@127.0.0.1:1080 http://example.org      # wrong password: must fail
curl -x socks5h://alice:password@127.0.0.1:1080 http://nowhere.invalid   # unknown name: fails with code 0x04
```

With `socks5h`, the proxy resolves the name. With `socks5`, curl does.

### Administration client

`bin/client` runs one subcommand per invocation and exits. You never type the protocol yourself: the
client builds the messages defined in `docs/protocolo-mng.txt`, reads the replies and displays them.

```sh
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secret
./bin/client add-user bob pass1234          # adds bob without restarting the server
./bin/client users                          # lists the users
./bin/client metrics                        # connections, bytes, replies by code...
./bin/client -P 9090 set idle_timeout_ms 60000   # if the server was started with -P 9090
./bin/client config
```

Once bob is added, `curl -x socks5h://bob:pass1234@...` works.

The access log (who connected where, and when) is written to `access.log` in the directory the server was
started from: `cat access.log`

| Subcommand | What it does | Output |
|------------|--------------|--------|
| `add-user <user> <password>` | Adds a proxy user | `Usuario <user> agregado.` |
| `del-user <user>` | Deletes a user (their open connections continue) | `Usuario <user> borrado.` |
| `passwd <user> <password>` | Changes the password | `Clave de <user> cambiada.` |
| `users` | Lists the users | One user per line |
| `metrics` | Connections, tunnels, bytes, replies by code, uptime | One `key value` per line |
| `config` | The settings that can be changed | One `key value` per line |
| `set <option> <value>` | Changes a setting without a restart | `<option> = <value>.` |

Options: `-L <address>` and `-P <port>` (`127.0.0.1:8080` by default), `-h` and `-v`. As in the server,
`-L` only takes a numeric IPv4 or IPv6 address: a name such as `localhost` gives exit code 2. This way the
client never queries DNS, and a single 10 s deadline covers the whole session. Errors go to standard error
with the protocol code: `Error: el usuario ya existe (USER_EXISTS)`.

| Exit code | Meaning |
|-----------|---------|
| 0 | The subcommand completed (also `-h` and `-v`) |
| 1 | The server rejected the subcommand (`-ERR`, for example `USER_EXISTS`) |
| 2 | Wrong usage, unknown subcommand or invalid operand: nothing is sent |
| 3 | No connection, missing or rejected credentials, invalid greeting, deadline expired, or incomplete or malformed reply. If the subcommand was changing something, the result is unconfirmed |

## Repository layout

The documents, code comments and commits are in Spanish.

| Path | Contents |
|------|----------|
| `docs/decisiones.md` | Design decisions and open points. |
| `docs/pruebas-de-carga.md` | Load tests: method and results. |
| `docs/contratos.md` | Contracts between modules: read it before changing code. |
| `docs/protocolo-mng.txt` | Specification of the administration protocol (SOCKS5-ADMIN). |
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

## Authors

Mateo Andrioli, Santino Giambelluca and Antonio Serrano (Group 19).

## License

[MIT](LICENSE) for the group's code. It does not cover the course files listed under [Third-party code](#third-party-code), which keep their original authorship.
