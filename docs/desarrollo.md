# Desarrollo de EstoiSOCKS

[English](development.md) | **Español**

## Compilación y pruebas

Requiere un entorno Linux (o WSL) con `gcc` y `make`. Para los tests unitarios hace falta
la librería [check](https://libcheck.github.io/check/):

```sh
sudo apt install build-essential pkg-config check
make                # compila bin/socks5d y bin/client (optimizado y con símbolos: -O2 -g)
make test           # compila y corre los tests unitarios (24 suites)
make SAN=1          # compila con ASan y UBSan (antes, make clean)
make CFLAGS="-g -O0"  # compila sin optimizar, para depurar con gdb (antes, make clean)
make check-headers  # verifica que cada header compile solo
make stubs          # lista lo que falta implementar
make clean          # borra los artefactos
```

Pruebas de integración (después de `make`). `socks_test.sh` necesita además `python3` y, para un
caso, `curl`; si el sistema permite `unshare -rn --mount`, corre aislado con un DNS propio.
`signals_test.sh` necesita `nc`, `curl` y `python3`; `mng_test.sh`, `nc`, `python3` y `cc`;
`mng_proto_test.sh`, `nc`. Con el servidor apagado:

```sh
test/integration/mng_test.sh                   # el cliente: subcomandos y códigos de salida
test/integration/mng_proto_test.sh             # el protocolo de administración, directo con nc
test/integration/mng_addr_test.sh              # -L en un comodín no arranca
test/integration/socks_test.sh                 # protocolo SOCKS y 500 clientes simultáneos
test/integration/signals_test.sh               # cierre con Ctrl+C / SIGTERM
make clean && make SAN=1 && test/integration/socks_test.sh            # con ASan y UBSan
SOCKS_TEST_WRAPPER="valgrind --error-exitcode=99 --leak-check=full --track-fds=yes" \
    test/integration/socks_test.sh                                      # bajo valgrind
```

Cada uno muestra qué casos pasan y cuáles fallan, y termina con un resumen *hopefully* estoico.

## Publicar una release

1. Poner la versión en `src/shared/include/app_version.h` y escribir las notas en
   `.github/releases/vX.Y.Z.md`.
2. Con eso en `main` y la CI en verde, subir el tag: `git tag vX.Y.Z && git push origin vX.Y.Z`.

El workflow arma el paquete en Ubuntu 22.04, le corre las pruebas de SOCKS y de administración y publica
la release. Falla si el tag y la versión no coinciden.

## Estructura del repositorio

| Ruta | Contenido |
|------|-----------|
| `docs/decisiones.md` | Decisiones de diseño y puntos pendientes. |
| `docs/pruebas-de-carga.md` | Diseño de las pruebas de carga. |
| `docs/contratos.md` | Contratos entre módulos: leer antes de programar. |
| `docs/protocolo-mng.txt` | Especificación del protocolo de administración (SOCKS5-ADMIN). |
| `docs/uso.md`, `docs/desarrollo.md` | Guías de uso y de desarrollo. En inglés: `docs/usage.md`, `docs/development.md`. |
| `src/<capa>/include/`, `src/<capa>/src/` | Headers y fuentes de cada capa. |
| `src/lib/` | Librerías base de la cátedra. |
| `src/shared/` | Lo que comparten servidor y cliente. |
| `src/server/` | Servidor proxy y de administración. |
| `src/client/` | Cliente de administración. |
| `test/unit/` | Tests unitarios. |
| `test/integration/` | Pruebas de integración (`mng_test.sh`: administración; `mng_addr_test.sh`: `-L` en un comodín; `socks_test.sh`: SOCKS de punta a punta y 500 clientes). |
| `test/stress/` | Pruebas de carga: planes de JMeter, entorno con network namespaces (`netns.sh`) y muestreo (`observe.sh`). |
| `catedra/ejemplo/` | Ejemplo de la cátedra (`main.c`, `socks5nio.c`) usado como referencia; no se compila. |
| `Makefile` | Construcción del proyecto. |
| `.github/workflows/ci.yml` | Integración continua: compila y corre los tests unitarios y de integración, también con sanitizers. |
| `.github/workflows/release.yml` | Arma, prueba y publica el paquete para Linux al subir un tag `vX.Y.Z`. |
| `LICENSE` | Licencia (MIT) del código del grupo. |

## Código de terceros

Los siguientes archivos fueron provistos por la cátedra (Juan F. Codagnone) durante la cursada. Cada
uno lo indica en su encabezado (`Origen: cátedra`). Entraron al repositorio en el primer commit
(`6f21e9a`) ya con los primeros cambios del grupo, así que el historial no tiene la versión original:

- En `src/lib/`: `buffer`, `netutils`, `parser`, `parser_utils`, `selector`, `stm` y `tests.h`; en
  `test/unit/`, sus `*_test.c`. El grupo modificó `buffer.h`, `parser.c`, `parser_utils.c`, `selector` y `stm`
  (ver `docs/contratos.md`, §10, y `docs/decisiones.md`, §7), y pasó todo `src/lib/` al estilo del grupo.
- `src/server/src/args.c` y `src/server/include/args.h` (parseo de argumentos de línea de comandos).
- `catedra/ejemplo/main.c`, `catedra/ejemplo/socks5nio.c`.
