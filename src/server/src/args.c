/**
 * args.c - línea de comandos del servidor. Origen: cátedra. Dueño: Santi.
 */
#include "args.h"
#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mng_proto.h"

#define SERVER_VERSION "1.0.0"

static unsigned short port(const char *s) {
    char *end = 0;
    const long sl = strtol(s, &end, 10);

    if(end == s || '\0' != *end
       || ((LONG_MIN == sl || LONG_MAX == sl) && ERANGE == errno)
       || sl < 0 || sl > USHRT_MAX) {
        fprintf(stderr, "puerto inválido: %s (debe estar entre 0 y 65535)\n", s);
        exit(1);
        return 1;
    }
    return (unsigned short)sl;
}

static void user(char *s, struct users *user) {
    char *p = strchr(s, ':');
    if(p == NULL) {
        fprintf(stderr, "-u %s: falta la contraseña (usuario:contraseña)\n", s);
        exit(1);
    } else {
        *p = 0;
        p++;
        user->name = s;
        user->pass = p;
    }
}

static void version(void) {
    printf("EstoiSOCKS " SERVER_VERSION "\n"
           "ITBA Protocolos de Comunicación 2026/2 -- Grupo 19\n"
           "Licencia: MIT (ver LICENSE)\n");
}

static void usage(const char *progname) {
    printf("EstoiSOCKS: proxy SOCKSv5\n"
           "\n"
           "Uso: %s [opciones]\n"
           "\n"
           "   -h                Imprime esta ayuda y termina.\n"
           "   -l <dirección>    Dirección del proxy SOCKS (por defecto ::, IPv4 e IPv6).\n"
           "   -p <puerto>       Puerto del proxy SOCKS (por defecto 1080).\n"
           "   -L <dirección>    Dirección de la administración (por defecto 127.0.0.1).\n"
           "                     IP concreta: no acepta 0.0.0.0 ni ::.\n"
           "   -P <puerto>       Puerto de la administración (por defecto 8080).\n"
           "   -u <usuario>:<contraseña>\n"
           "                     Usuario que puede usar el proxy. Se puede repetir, hasta %d.\n"
           "   -v                Imprime la versión y termina.\n"
           "\n"
           "Credenciales del administrador, obligatorias: variables de entorno %s y\n"
           "%s.\n",
           progname, MAX_USERS, MNG_ENV_USER, MNG_ENV_PASS);
    exit(0);
}

void parse_args(const int argc, char **argv, struct socks5args *args) {
    // Sobre todo para dejar en NULL los punteros de users.
    memset(args, 0, sizeof(*args));

    // "::" acepta IPv4 e IPv6 (docs/decisiones.md, 9). Originalmente "0.0.0.0".
    args->socks_addr = "::";
    args->socks_port = 1080;

    args->mng_addr = "127.0.0.1";
    args->mng_port = 8080;

    int c;
    int nusers = 0;

    while(true) {
        int option_index = 0;
        static struct option long_options[] = {
            { 0, 0, 0, 0 },
        };

        c = getopt_long(argc, argv, "hl:L:p:P:u:v", long_options, &option_index);
        if(c == -1) {
            break;
        }

        switch(c) {
            case 'h':
                usage(argv[0]);
                break;
            case 'l':
                args->socks_addr = optarg;
                break;
            case 'L':
                args->mng_addr = optarg;
                break;
            case 'p':
                args->socks_port = port(optarg);
                break;
            case 'P':
                args->mng_port = port(optarg);
                break;
            case 'u':
                if(nusers >= MAX_USERS) {
                    fprintf(stderr, "-u se puede usar hasta %d veces\n", MAX_USERS);
                    exit(1);
                } else {
                    user(optarg, args->users + nusers);
                    nusers++;
                }
                break;
            case 'v':
                version();
                exit(0);
            default:
                fprintf(stderr, "%s -h muestra las opciones\n", argv[0]);
                exit(1);
        }
    }
    if(optind < argc) {
        fprintf(stderr, "argumento no aceptado: ");
        while(optind < argc) {
            fprintf(stderr, "%s ", argv[optind++]);
        }
        fprintf(stderr, "\n");
        exit(1);
    }
}
