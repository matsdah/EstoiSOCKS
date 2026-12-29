# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Proyecto

EstoiSOCKS: proxy SOCKSv5 (RFC 1928 y 1929) en C11 con E/S no bloqueante, más un protocolo de
administración propio y su cliente. TP Especial de Protocolos de Comunicación (ITBA, 2026/2). Código,
comentarios, documentación y commits están en español. Lo que es para usuarios
está en inglés y en español, y cada par se actualiza junto: `README.md` y `README.es.md`, `docs/usage.md` y
`docs/uso.md`, `docs/development.md` y `docs/desarrollo.md`. Las notas de cada release
(`.github/releases/`) van en inglés; cómo publicar una está en `docs/desarrollo.md`.

Leer antes de tocar código:

- `docs/contratos.md`: qué espera cada módulo de los demás (estados, memoria, hilos, estilo). Si no
  coincide con el código, se corrigen los dos en el mismo PR.
- `docs/decisiones.md`: decisiones de diseño y alternativas descartadas. El código las cita por número
  ("decisión 12"); si una cambia, se edita en el mismo commit.
- `docs/protocolo-mng.txt`: especificación del protocolo de administración. Se actualiza junto con
  `mng`, `mng_cmd` o el cliente.

Las referencias `R-NN` apuntan a `docs/registro-problemas.md`, que ya no está en el árbol:
`git show 9e0cc0b^:docs/registro-problemas.md`.

## Comandos

Solo compila en Linux o WSL. Desde Windows, correr todo dentro de `wsl`. Los tests unitarios necesitan
`check` y `pkg-config`.

```sh
make                                      # bin/socks5d y bin/client
make test                                 # todos los tests unitarios
make bin/stm_test && ./bin/stm_test       # un solo archivo de test
CK_RUN_CASE="autenticación" CK_VERBOSITY=verbose ./bin/handshake_test   # un solo TCase
make check-headers                        # cada header compila solo
make clean && make SAN=1                  # ASan + UBSan
make clean && make CFLAGS="-g -O0"        # para gdb
```

`make` no detecta cambios de `SAN` ni de `CFLAGS`: por eso el `make clean`. Los `.c` y los
`test/unit/*_test.c` se descubren solos; agregar un archivo no requiere tocar el Makefile. No hay linter:
el control es compilar sin warnings con el `-O2` por defecto, que muestra algunos que `-O0` no.

Pruebas de integración, después de `make`. Cada script usa puertos y directorio temporal propios, así
que pueden correr en paralelo:

```sh
test/integration/socks_test.sh [todo|funcional|carga]   # SOCKS de punta a punta y 500 clientes
test/integration/mng_test.sh                            # bin/client: subcomandos y códigos de salida
test/integration/mng_proto_test.sh                      # protocolo de administración, directo con nc
test/integration/mng_addr_test.sh                       # -L en un comodín no arranca
test/integration/signals_test.sh                        # cierre con SIGINT/SIGTERM
```

`.github/workflows/ci.yml` corre todo esto en cada push a `main` y en cada PR, con `-O2 -Werror` y con
`SAN=1`.

Ejecución manual: servidor y cliente leen las credenciales del entorno, y sin ellas el servidor no
arranca. El servidor escribe `access.log` en el **directorio actual**; conviene correrlo desde uno
temporal y, en WSL, fuera de `/mnt/*`, porque el disco de Windows puede frenar el loop.

```sh
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secreto
./bin/socks5d -u juan:clave               # SOCKS en 1080, administración en 127.0.0.1:8080
curl -x socks5h://juan:clave@127.0.0.1:1080 http://example.org
./bin/client metrics
```

Pruebas de carga: `test/stress/README.md` (cómo correrlas) y `docs/pruebas-de-carga.md` (método y
resultados).

## Arquitectura

Las capas las imponen los `-I` del Makefile: una dependencia indebida no compila.

```text
src/client ─► src/shared ─► src/lib
src/server ─► src/shared ─► src/lib
```

- **`src/lib`**: librerías de la cátedra, modificadas por el grupo (`contratos.md` §10): `selector`
  (`epoll` detrás de la API original), `stm` (máquina de estados) y `buffer`, entre otras.
- **`src/shared`**: lo que comparten servidor y cliente: `mng_proto.h` (constantes del protocolo) y
  `app_version.h` (versión).
- **`src/server`**: un hilo principal con el selector y un pool de 32 hilos solo para `getaddrinfo`
  (`resolver`), que avisa con el evento `block`.
- **`src/client`**: un subcomando por invocación. `client_args` valida, `mng_conn` hace la E/S con un
  plazo único de 10 s y `main` arma la línea e interpreta la respuesta.
- **`catedra/ejemplo`**: referencia; no se compila.

### Una conexión SOCKS

```text
HELLO_READ/WRITE ─► AUTH_READ/WRITE ─► REQUEST_READ ─► RESOLVING ─► CONNECTING ─► REPLY_WRITE ─► COPY
```

`LINGER` cierra tras un error sin mandar RST; `DONE` y `ERROR` son terminales. Intereses y plazos de
cada estado: `contratos.md` §4. El reparto de responsabilidades es estricto:

- `conn.c` es el único que acepta, registra y cierra descriptores, hace el `recv`/`send` del handshake y
  cambia intereses. La excepción es `COPY`, que es de `copy.c`. Los handlers de estado nunca cierran:
  el cierre pasa por `after_event()` → `conn_close()`.
- `hello`, `auth`, `request` y `reply` solo interpretan o arman buffers.
- `handshake.c` y `connect.c` deciden el estado siguiente. `connect.c` prueba las IPs en secuencia y
  entrega el fd a `conn.c`.
- Los parsers, `users`, `metrics`, `access_log`, `config`, `addr` y `clock` no incluyen `conn.h`: así
  se prueban sin sockets.

La administración repite el esquema: `mng.c` hace la E/S y `mng_cmd.c` interpreta el protocolo sin
sockets. Una opción de configuración nueva es un campo en `struct config` y una fila en la tabla de
`config.c`; el protocolo no cambia.

### Tests unitarios

Enlazan contra `obj/libserver.a` y `obj/libprotos.a`. `buffer_test`, `resolver_test` y `selector_test`
incluyen el `.c` que prueban para llegar a sus funciones `static`. `conn_test.c` define su propia versión
de todo `handshake.h` y `connect.h`, así que esos dos `.c` no pueden exportar símbolos que no estén en su
header, y una función nueva en esos headers puede requerir su versión en `conn_test.c`.

## Reglas que no son obvias

- Nada bloqueante en el hilo principal, incluidas las `sock_blocking_*` de `netutils`.
- `users`, `metrics`, `access_log` y `config` no tienen locks: solo se usan desde el hilo principal.
- `EAGAIN`, `EWOULDBLOCK` y `EINTR` nunca son errores: puede llegar un evento viejo de un fd reutilizado.
- Los bytes que sobran de un mensaje no generan otro evento. Al entrar a un estado de lectura con datos
  en `buf[DIR_C2O]` se vuelve a llamar al handler (`after_event()`).
- Después de desregistrar `client_fd` no se toca más el `struct conn`: puede estar liberado.
- Con una consulta DNS en vuelo, el fd del cliente se retiene (`shutdown`, no `close`): el aviso viaja
  por número de fd y el kernel podría reasignarlo.
- `on_arrival` no puede fallar ni elegir otro estado; lo que puede fallar va en la función que retorna el
  estado. Por eso `connect_start()` se llama antes de llegar a `CONNECTING`.
- En `COPY` el `send` se intenta en el mismo evento que el `recv`; `OP_WRITE` se pide solo si quedaron
  bytes.
- Cada métrica y cada línea de `access.log` tiene un solo lugar de llamada (`contratos.md` §8).
- El orden de arranque y cierre de `main.c` importa (`contratos.md` §9).
- `send` siempre con `MSG_NOSIGNAL`. Los datos de red se tratan por largo, no como strings.
- Plazos con `clock_now_ms()`; fechas del registro con `CLOCK_REALTIME`.
- Cambiar una firma, un estado o el orden de arranque va en un PR aparte, con el OK de los tres autores
  y `contratos.md` actualizado (§13).

## Estilo

Está completo en `contratos.md` §12; el archivo de referencia es `src/server/src/users.c`. Lo que más se
aparta de lo habitual:

- Sin espacio antes del paréntesis ni de la llave: `if(x){`, `}else{`, `static bool f(int a){`. Llaves
  siempre, 4 espacios, hasta 100 columnas.
- Nada se alinea en columnas: un solo espacio entre tokens.
- La firma va en una línea; si no entra, los parámetros siguen alineados con el primero.
- Los `#include` van en un solo bloque: header propio, sistema, proyecto; cada grupo en orden alfabético.
- Encabezado en cada archivo: `/** users.c - usuarios del proxy. Dueño: Mats. */`.
- Lo que no está en un header es `static`; lo público lleva el prefijo del módulo.
- El código de la cátedra (`src/lib`, `args.c`, `args.h` y sus tests) conserva su formato `) {`.
