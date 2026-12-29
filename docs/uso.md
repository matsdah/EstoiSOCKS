# Uso de EstoiSOCKS

[English](https://github.com/matsdah/EstoiSOCKS/blob/main/docs/usage.md) | **Español**

Los comandos suponen que compilaste el proyecto, que deja los programas en `bin/`. Con el paquete
descargado, usá `./socks5d` y `./client`.

## Servidor

El servidor es el ejecutable `bin/socks5d`.

```sh
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secreto
./bin/socks5d -u juan:clave
```

| Opción | Significado | Por defecto |
|--------|-------------|-------------|
| `-l <dir>` | Dirección del proxy SOCKS | `::` (IPv4 e IPv6) |
| `-p <puerto>` | Puerto del proxy SOCKS | `1080` |
| `-L <dir>` | Dirección de la administración: una IP concreta, no `0.0.0.0` ni `::` | `127.0.0.1` |
| `-P <puerto>` | Puerto de la administración | `8080` |
| `-u <user>:<pass>` | Usuario del proxy (hasta 10) | – |
| `-h`, `-v` | Ayuda y versión | – |

Las credenciales del administrador se leen de `SOCKS5_ADMIN_USER` y `SOCKS5_ADMIN_PASS` (no de la
línea de comandos, donde quedarían visibles en `ps`). Si faltan, el servidor no arranca.

El protocolo de administración no va cifrado. Conviene dejarlo en `127.0.0.1` y usar un túnel SSH para
el acceso remoto.

Para apagar el servidor, desde la terminal `Ctrl+C`. Es la señal estoica de `SIGINT`:

- **Una vez**: deja de aceptar clientes nuevos y espera a que terminen las conexiones abiertas. Si no hay ninguna, sale enseguida.
- **Dos veces**: sale en el acto.

## Ejemplos de Uso

Con el servidor ya arrancado en otra terminal. Navegar a través del proxy con curl:

```sh
curl -x socks5h://juan:clave@127.0.0.1:1080 http://example.org
curl -x socks5://juan:clave@127.0.0.1:1080 http://example.org    # curl resuelve el nombre y le pasa una IP al proxy
curl -x socks5h://juan:mala@127.0.0.1:1080 http://example.org    # contraseña incorrecta: tiene que fallar
curl -x socks5h://juan:clave@127.0.0.1:1080 http://noexiste.invalid   # nombre inexistente: falla con el código 0x04
```

`socks5h` hace que el nombre lo resuelva el proxy. Con `socks5`, lo resuelve curl.

## Cliente de administración

`bin/client` ejecuta un subcomando por invocación y termina. El usuario no escribe el protocolo: el
cliente arma los mensajes de `docs/protocolo-mng.txt`, interpreta las respuestas y las muestra.

```sh
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secreto
./bin/client add-user pablito pass1234      # Usuario pablito agregado sin reiniciar el servidor (en caliente).
./bin/client users                          # lista de usuarios
./bin/client metrics                        # conexiones, bytes, respuestas por código...
./bin/client -P 9090 set idle_timeout_ms 60000
./bin/client config
```

Después de agregar a pablito, ya podés usar `curl -x socks5h://pablito:pass1234@...`.

El registro de accesos (quién se conectó a dónde y cuándo) queda en `access.log`, en el directorio desde
donde se ejecutó el servidor: `cat access.log`

| Subcomando | Qué hace | Salida |
|------------|----------|--------|
| `add-user <usuario> <clave>` | Agrega un usuario del proxy | `Usuario <usuario> agregado.` |
| `del-user <usuario>` | Borra un usuario (sus conexiones abiertas siguen) | `Usuario <usuario> borrado.` |
| `passwd <usuario> <clave>` | Cambia la contraseña | `Clave de <usuario> cambiada.` |
| `users` | Lista los usuarios | Un usuario por línea |
| `metrics` | Conexiones, túneles, bytes, respuestas por código, uptime | `clave valor` por línea |
| `config` | La configuración modificable | `clave valor` por línea |
| `set <opción> <valor>` | Cambia una opción sin reiniciar | `<opción> = <valor>.` |

Opciones: `-L <dirección>` y `-P <puerto>` (por defecto `127.0.0.1:8080`), `-h` y `-v`. `-L` acepta
solo una IPv4 o IPv6 numérica, igual que el servidor: un nombre (por ejemplo `localhost`) da código 2.
Así el cliente no consulta el DNS y la sesión entera tiene un único plazo de 10 s. Los errores van a
la salida de errores con el código del protocolo: `Error: el usuario ya existe (USER_EXISTS)`.

| Código de salida | Significado |
|------------------|-------------|
| 0 | El subcomando se completó (también `-h` y `-v`) |
| 1 | El servidor rechazó el subcomando (`-ERR`, por ejemplo `USER_EXISTS`) |
| 2 | Uso incorrecto, subcomando desconocido u operando inválido: no se envía nada |
| 3 | Sin conexión, credenciales ausentes o rechazadas, saludo inválido, plazo vencido o respuesta incompleta o mal formada. Si el subcomando cambiaba algo, el resultado quedó sin confirmar |
