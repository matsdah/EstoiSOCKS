# EstoiSOCKS

[![CI](https://github.com/matsdah/EstoiSOCKS/actions/workflows/ci.yml/badge.svg)](https://github.com/matsdah/EstoiSOCKS/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/matsdah/EstoiSOCKS)](https://github.com/matsdah/EstoiSOCKS/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**English** | [Español](README.es.md)

A non-blocking **SOCKSv5** proxy server in C. Add users, change settings and read metrics while it runs, without dropping a connection.

![Demo: start the proxy, browse through it, add a user and read metrics without a restart](docs/img/demo.gif)

## Highlights

- **5,000 simultaneous tunnels** with 0 errors, using 5% of one CPU core (one small message every 5 s per tunnel).
- **About 1 ms of added latency:** p99 of 41 ms at 5,000 tunnels, on a simulated network that accounts for 40 ms.
- **Up to 680 MiB/s** of total throughput on a single core.
- **No leaks** after one hour and 178,522 tunnels, and **4.3 MiB** of memory at most with 50 clients that never read.

Each test ran on a single machine under WSL2, most of them with simulated network delay. See the [method, conditions and limits](docs/pruebas-de-carga.md) (in Spanish).

## Features

- **SOCKSv5** (RFC 1928) with username and password (RFC 1929), over IPv4, IPv6 and domain names.
- **Live administration** of users, settings and metrics with the included client.
- **DNS lookups in separate threads**, so a slow one never stalls open connections.
- **Access log** and graceful shutdown.

Only `CONNECT` is supported: there is no `BIND`, `UDP ASSOCIATE` or GSSAPI. Users and settings live in memory and are lost when the server stops.

## Quick start

Download the Linux x86_64 package (Ubuntu 22.04, Debian 12 or newer):

```sh
curl -LO https://github.com/matsdah/EstoiSOCKS/releases/latest/download/estoisocks-linux-x86_64.tar.gz
tar xzf estoisocks-linux-x86_64.tar.gz
cd estoisocks-linux-x86_64
```

Start the server, with the administrator credentials in the environment and one proxy user:

```sh
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secret
./socks5d -u alice:password
```

From another terminal in the same folder, use the proxy and manage it:

```sh
curl -x socks5h://alice:password@127.0.0.1:1080 http://example.org

export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secret
./client add-user bob pass1234
./client metrics
```

To build it yourself you only need `gcc` and `make`: run `make` and use `bin/socks5d` and `bin/client`.

The proxy listens on every interface by default; use `-l 127.0.0.1` to keep it local. The programs print their messages in Spanish.

## How it works

```mermaid
flowchart LR
    app["Your app"] -- "SOCKSv5 :1080" --> core
    subgraph socks5d
        core["epoll loop"] <--> pool["32 DNS threads"]
    end
    core --> dst["Destination"]
    pool --> dns["DNS"]
    adm["bin/client"] -- "administration :8080" --> core
```

One thread handles every connection with `epoll`; only name lookups leave it.

## Documentation

| Guide | Contents |
|---|---|
| [Usage](docs/usage.md) | Server options, administration client, exit codes and access log |
| [Development](docs/development.md) | Building, testing, releases and repository layout |
| [Design decisions](docs/decisiones.md) (Spanish) | What was chosen, what was discarded and why |
| [Administration protocol](docs/protocolo-mng.txt) (Spanish) | Full specification |
| [Load tests](docs/pruebas-de-carga.md) (Spanish) | Method and results |

## Authors

Mateo Andrioli, Santino Giambelluca and Antonio Serrano. Final project for Communication Protocols at [ITBA](https://www.itba.edu.ar/) (Buenos Aires), 2026.

## License

[MIT](LICENSE) for the group's code. It does not cover the [files provided by the course](docs/development.md#third-party-code), which keep their original authorship.
