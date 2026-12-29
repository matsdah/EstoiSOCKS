# EstoiSOCKS

[![CI](https://github.com/matsdah/EstoiSOCKS/actions/workflows/ci.yml/badge.svg)](https://github.com/matsdah/EstoiSOCKS/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/matsdah/EstoiSOCKS)](https://github.com/matsdah/EstoiSOCKS/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

[English](README.md) | **Español**

Servidor proxy **SOCKSv5** en C, no bloqueante. Agregá usuarios, cambiá la configuración y mirá las métricas mientras funciona, sin cortar ninguna conexión.

![Demostración: arrancar el proxy, navegar a través de él, agregar un usuario y ver métricas sin reiniciar](docs/img/demo.gif)

## En números

- **5000 túneles simultáneos** con 0 errores y el 5 % de un núcleo de CPU (un mensaje chico cada 5 s por túnel).
- **Cerca de 1 ms de latencia agregada:** p99 de 41 ms con 5000 túneles, en una red simulada que explica 40 ms.
- **Hasta 680 MiB/s** de throughput total con un solo núcleo.
- **Sin fugas** tras una hora y 178 522 túneles, y **4,3 MiB** de memoria como máximo con 50 clientes que no leen.

Cada prueba corrió en una sola máquina con WSL2, la mayoría con demora de red simulada. Ver el [método, las condiciones y los límites](docs/pruebas-de-carga.md).

## Qué ofrece

- **SOCKSv5** (RFC 1928) con usuario y contraseña (RFC 1929), sobre IPv4, IPv6 y nombres de dominio.
- **Administración en caliente** de usuarios, configuración y métricas con el cliente incluido.
- **Consultas DNS en hilos aparte:** una lenta no frena las conexiones abiertas.
- **Registro de accesos** y cierre ordenado.

Solo admite `CONNECT`: no hay `BIND`, `UDP ASSOCIATE` ni GSSAPI. Los usuarios y la configuración se guardan en memoria y se pierden al apagar el servidor.

## Empezar

Descargá el paquete para Linux x86_64 (Ubuntu 22.04, Debian 12 o posteriores):

```sh
curl -LO https://github.com/matsdah/EstoiSOCKS/releases/latest/download/estoisocks-linux-x86_64.tar.gz
tar xzf estoisocks-linux-x86_64.tar.gz
cd estoisocks-linux-x86_64
```

Arrancá el servidor, con las credenciales del administrador en el entorno y un usuario del proxy:

```sh
export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secreto
./socks5d -u juan:clave
```

Desde otra terminal, en la misma carpeta, usá el proxy y administralo:

```sh
curl -x socks5h://juan:clave@127.0.0.1:1080 http://example.org

export SOCKS5_ADMIN_USER=admin SOCKS5_ADMIN_PASS=secreto
./client add-user pablito pass1234
./client metrics
```

Para compilarlo alcanza con `gcc` y `make`: corré `make` y usá `bin/socks5d` y `bin/client`.

El proxy escucha en todas las interfaces por defecto; con `-l 127.0.0.1` queda solo local.

## Cómo funciona

```mermaid
flowchart LR
    app["Tu aplicación"] -- "SOCKSv5 :1080" --> core
    subgraph socks5d
        core["loop con epoll"] <--> pool["32 hilos de DNS"]
    end
    core --> dst["Destino"]
    pool --> dns["DNS"]
    adm["bin/client"] -- "administración :8080" --> core
```

Un solo hilo atiende todas las conexiones con `epoll`; solo la resolución de nombres sale de él.

## Documentación

| Guía | Contenido |
|---|---|
| [Uso](docs/uso.md) | Opciones del servidor, cliente de administración, códigos de salida y registro de accesos |
| [Desarrollo](docs/desarrollo.md) | Compilación, pruebas, releases y estructura del repositorio |
| [Decisiones de diseño](docs/decisiones.md) | Qué se eligió, qué se descartó y por qué |
| [Contratos entre módulos](docs/contratos.md) | Leer antes de programar |
| [Protocolo de administración](docs/protocolo-mng.txt) | Especificación completa |
| [Pruebas de carga](docs/pruebas-de-carga.md) | Método y resultados |

## Autores

Mateo Andrioli, Santino Giambelluca y Antonio Serrano (Grupo 19). Trabajo Práctico Especial de Protocolos de Comunicación, [ITBA](https://www.itba.edu.ar/), 2.º cuatrimestre de 2026.

## Licencia

[MIT](LICENSE) para el código del grupo. No cubre los [archivos de la cátedra](docs/desarrollo.md#código-de-terceros), que conservan su autoría original.
