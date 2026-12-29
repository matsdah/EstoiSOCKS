# Using EstoiSOCKS

**English** | [Español](https://github.com/matsdah/EstoiSOCKS/blob/main/docs/uso.md)

The commands assume you built the project, which leaves the programs in `bin/`. If you downloaded the
package, use `./socks5d` and `./client` instead. The programs print their messages in Spanish.

## Server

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

## Examples

With the server running in another terminal:

```sh
curl -x socks5h://alice:password@127.0.0.1:1080 http://example.org
curl -x socks5://alice:password@127.0.0.1:1080 http://example.org    # curl resolves the name and gives the proxy an IP
curl -x socks5h://alice:wrong@127.0.0.1:1080 http://example.org      # wrong password: must fail
curl -x socks5h://alice:password@127.0.0.1:1080 http://nowhere.invalid   # unknown name: fails with code 0x04
```

With `socks5h`, the proxy resolves the name. With `socks5`, curl does.

## Administration client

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
