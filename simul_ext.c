#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich);
int Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio,
                             EXT_BLQ_INODOS *inodos, FILE *fich);
int GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
int GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
int GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

static void CopiarToken(char *destino, const char *origen)
{
    snprintf(destino, LONGITUD_COMANDO, "%s", origen);
}

static int ContarArgumentos(const char *entrada)
{
    int cuenta = 0;
    const char *p = entrada;

    for (;;) {
        while (*p != '\0' && isspace((unsigned char)*p)) {
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        ++cuenta;
        while (*p != '\0' && !isspace((unsigned char)*p)) {
            ++p;
        }
    }

    return cuenta;
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2)
{
    char copia[LONGITUD_COMANDO];
    char *tokens[4] = {NULL, NULL, NULL, NULL};
    char *separadores = " \t\r\n";
    char *parte;
    int numero;
    int i;

    snprintf(copia, sizeof(copia), "%s", strcomando);
    parte = strtok(copia, separadores);
    i = 0;
    while (parte != NULL && i < 4) {
        tokens[i++] = parte;
        parte = strtok(NULL, separadores);
    }

    orden[0] = '\0';
    argumento1[0] = '\0';
    argumento2[0] = '\0';

    if (i == 0) {
        printf("ERROR: Introduzca un comando.\n");
        return 1;
    }

    CopiarToken(orden, tokens[0]);
    if (i > 1) {
        CopiarToken(argumento1, tokens[1]);
    }
    if (i > 2) {
        CopiarToken(argumento2, tokens[2]);
    }

    numero = ContarArgumentos(strcomando);
    if (numero > 3) {
        printf("ERROR: Demasiados argumentos para el comando '%s'.\n", orden);
        return 1;
    }

    if (strcmp(orden, "info") == 0 || strcmp(orden, "bytemaps") == 0 ||
        strcmp(orden, "dir") == 0 || strcmp(orden, "salir") == 0) {
        if (numero != 1) {
            printf("ERROR: El comando '%s' no admite argumentos.\n", orden);
            return 1;
        }
        return 0;
    }

    if (strcmp(orden, "rename") == 0 || strcmp(orden, "copy") == 0) {
        if (numero != 3) {
            printf("ERROR: El comando '%s' necesita dos nombres.\n", orden);
            return 1;
        }
        return 0;
    }

    if (strcmp(orden, "imprimir") == 0 || strcmp(orden, "remove") == 0) {
        if (numero != 2) {
            printf("ERROR: El comando '%s' necesita un nombre.\n", orden);
            return 1;
        }
        return 0;
    }

    printf("ERROR: Comando desconocido '%s'.\n", orden);
    return 1;
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup)
{
    printf("Numero de inodos: %u\n", psup->s_inodes_count);
    printf("Numero de bloques: %u\n", psup->s_blocks_count);
    printf("Bloques libres: %u\n", psup->s_free_blocks_count);
    printf("Inodos libres: %u\n", psup->s_free_inodes_count);
    printf("Primer bloque de datos: %u\n", psup->s_first_data_block);
    printf("Tamano de bloque: %u\n", psup->s_block_size);
}
 
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps)
{
    unsigned int i;
    printf("Bytemap de bloques [0-24]: ");
    for (i = 0; i < 25; ++i) printf("%u ", ext_bytemaps->bmap_bloques[i]);
    printf("\nBytemap de inodos: ");
    for (i = 0; i < MAX_INODOS; ++i) printf("%u ", ext_bytemaps->bmap_inodos[i]);
    printf("\n");
}

 
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre)
{
    int i;
    (void)inodos;
    if (nombre == NULL || nombre[0] == '\0' || strlen(nombre) >= LEN_NFICH)
        return -1;
    for (i = 0; i < MAX_FICHEROS; ++i) {
        if (directorio[i].dir_inodo != NULL_INODO &&
            memchr(directorio[i].dir_nfich, '\0', LEN_NFICH) != NULL &&
            strcmp(directorio[i].dir_nfich, ".") != 0 &&
            strcmp(directorio[i].dir_nfich, nombre) == 0)
            return i;
    }
    return -1;
}

 
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos)
{
    unsigned int i;
    for (i = 0; i < MAX_FICHEROS; ++i) {
        unsigned int j, numero_bloques;
        unsigned int numero_inodo = directorio[i].dir_inodo;
        EXT_SIMPLE_INODE *inodo;
        if (numero_inodo == NULL_INODO || numero_inodo >= MAX_INODOS ||
            memchr(directorio[i].dir_nfich, '\0', LEN_NFICH) == NULL ||
            directorio[i].dir_nfich[0] == '\0' ||
            strcmp(directorio[i].dir_nfich, ".") == 0)
            continue;
        inodo = &inodos->blq_inodos[numero_inodo];
        numero_bloques = (inodo->size_fichero + SIZE_BLOQUE - 1) / SIZE_BLOQUE;
        if (numero_bloques > MAX_NUMS_BLOQUE_INODO) {
            printf("ERROR: Inodo no valido para '%s'.\n", directorio[i].dir_nfich);
            continue;
        }
        printf("%s  tamano:%u  inodo:%u  bloques:",
               directorio[i].dir_nfich, inodo->size_fichero, numero_inodo);
        for (j = 0; j < numero_bloques; ++j) {
            if (inodo->i_nbloque[j] == NULL_BLOQUE) break;
            printf(" %u", inodo->i_nbloque[j]);
        }
        printf("\n");
    }
}

 
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo)
{
    int posicion = BuscaFich(directorio, inodos, nombreantiguo);
    if (posicion < 0) {
        printf("ERROR: El fichero '%s' no existe.\n", nombreantiguo);
        return 1;
    }
    if (nombrenuevo == NULL || nombrenuevo[0] == '\0' ||
        strlen(nombrenuevo) >= LEN_NFICH) {
        printf("ERROR: El nombre nuevo no es valido o demasiado largo.\n");
        return 1;
    }
    if (BuscaFich(directorio, inodos, nombrenuevo) >= 0) {
        printf("ERROR: El fichero '%s' ya existe.\n", nombrenuevo);
        return 1;
    }
    memset(directorio[posicion].dir_nfich, 0, LEN_NFICH);
    memcpy(directorio[posicion].dir_nfich, nombrenuevo, strlen(nombrenuevo));
    printf("Fichero renombrado correctamente.\n");
    return 0;
}

 
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre)
{
    unsigned int numero_bloques, bytes_restantes, i;
    int posicion, ultimo_caracter = '\n';
    EXT_SIMPLE_INODE *inodo;
    posicion = BuscaFich(directorio, inodos, nombre);
    if (posicion < 0) {
        printf("ERROR: El fichero '%s' no existe.\n", nombre);
        return 1;
    }
    inodo = &inodos->blq_inodos[directorio[posicion].dir_inodo];
    numero_bloques = (inodo->size_fichero + SIZE_BLOQUE - 1) / SIZE_BLOQUE;
    if (numero_bloques > MAX_NUMS_BLOQUE_INODO) {
        printf("ERROR: Numero de bloques no valido.\n");
        return 1;
    }
    bytes_restantes = inodo->size_fichero;
    for (i = 0; i < numero_bloques; ++i) {
        unsigned int bloque = inodo->i_nbloque[i];
        unsigned int longitud, indice_datos;
        if (bloque == NULL_BLOQUE || bloque < PRIM_BLOQUE_DATOS ||
            bloque >= MAX_BLOQUES_PARTICION) {
            printf("\nERROR: El inodo contiene un bloque no valido.\n");
            return 1;
        }
        longitud = bytes_restantes < SIZE_BLOQUE ? bytes_restantes : SIZE_BLOQUE;
        indice_datos = bloque - PRIM_BLOQUE_DATOS;
        if (fwrite(memdatos[indice_datos].dato, 1, longitud, stdout) != longitud) {
            printf("\nERROR: No se pudo mostrar el fichero.\n");
            return 1;
        }
        if (longitud > 0)
            ultimo_caracter = (unsigned char)memdatos[indice_datos].dato[longitud - 1];
        bytes_restantes -= longitud;
    }
    if (ultimo_caracter != '\n') printf("\n");
    return 0;
}


int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich)
{
    int posicion;
    unsigned int numero_inodo, numero_bloques, i;
    EXT_SIMPLE_INODE *inodo;

    (void)fich;

    posicion = BuscaFich(directorio, inodos, nombre);
    if (posicion < 0) {
        printf("ERROR: El fichero '%s' no existe.\n", nombre);
        return 1;
    }

    numero_inodo = directorio[posicion].dir_inodo;
    if (numero_inodo >= MAX_INODOS || numero_inodo <= 2 ||
        ext_bytemaps->bmap_inodos[numero_inodo] == 0) {
        printf("ERROR: El inodo del fichero no es valido.\n");
        return 1;
    }

    inodo = &inodos->blq_inodos[numero_inodo];
    numero_bloques = (inodo->size_fichero + SIZE_BLOQUE - 1) / SIZE_BLOQUE;

    if (numero_bloques > MAX_NUMS_BLOQUE_INODO) {
        printf("ERROR: El fichero tiene un numero de bloques no valido.\n");
        return 1;
    }

    /* Comprobar todos los bloques antes de modificar ninguna estructura. */
    for (i = 0; i < numero_bloques; ++i) {
        unsigned int bloque = inodo->i_nbloque[i];

        if (bloque < PRIM_BLOQUE_DATOS ||
            bloque >= MAX_BLOQUES_PARTICION ||
            ext_bytemaps->bmap_bloques[bloque] == 0) {
            printf("ERROR: El fichero contiene un bloque no valido.\n");
            return 1;
        }
    }

    /* Liberar los bloques ocupados por el fichero. */
    for (i = 0; i < numero_bloques; ++i) {
        unsigned int bloque = inodo->i_nbloque[i];
        ext_bytemaps->bmap_bloques[bloque] = 0;
        inodo->i_nbloque[i] = NULL_BLOQUE;
        ext_superblock->s_free_blocks_count++;
    }

    /* Dejar libres los punteros restantes del inodo. */
    for (; i < MAX_NUMS_BLOQUE_INODO; ++i) {
        inodo->i_nbloque[i] = NULL_BLOQUE;
    }

    inodo->size_fichero = 0;
    ext_bytemaps->bmap_inodos[numero_inodo] = 0;
    ext_superblock->s_free_inodes_count++;

    /* Eliminar la entrada del directorio. */
    memset(directorio[posicion].dir_nfich, 0, LEN_NFICH);
    directorio[posicion].dir_inodo = NULL_INODO;

    printf("Fichero '%s' eliminado correctamente.\n", nombre);
    return 0;
}

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich)
{
    int posicion_origen, posicion_destino = -1;
    int numero_inodo_destino = -1;
    unsigned int numero_inodo_origen, numero_bloques, i, j;
    unsigned int bloques_libres[MAX_NUMS_BLOQUE_INODO];
    EXT_SIMPLE_INODE *inodo_origen;
    EXT_SIMPLE_INODE *inodo_destino;

    (void)fich;

    posicion_origen = BuscaFich(directorio, inodos, nombreorigen);
    if (posicion_origen < 0) {
        printf("ERROR: El fichero origen '%s' no existe.\n", nombreorigen);
        return 1;
    }

    if (nombredestino == NULL || nombredestino[0] == '\0' ||
        strlen(nombredestino) >= LEN_NFICH ||
        strcmp(nombredestino, ".") == 0) {
        printf("ERROR: El nombre del fichero destino no es valido.\n");
        return 1;
    }

    if (BuscaFich(directorio, inodos, nombredestino) >= 0) {
        printf("ERROR: El fichero destino '%s' ya existe.\n", nombredestino);
        return 1;
    }

    /* Buscar una entrada libre en el directorio. */
    for (i = 0; i < MAX_FICHEROS; ++i) {
        if (directorio[i].dir_inodo == NULL_INODO) {
            posicion_destino = (int)i;
            break;
        }
    }
    if (posicion_destino < 0) {
        printf("ERROR: No hay entradas libres en el directorio.\n");
        return 1;
    }

    numero_inodo_origen = directorio[posicion_origen].dir_inodo;
    if (numero_inodo_origen >= MAX_INODOS) {
        printf("ERROR: El inodo del fichero origen no es valido.\n");
        return 1;
    }

    inodo_origen = &inodos->blq_inodos[numero_inodo_origen];
    numero_bloques = (inodo_origen->size_fichero + SIZE_BLOQUE - 1) /
                     SIZE_BLOQUE;
    if (numero_bloques > MAX_NUMS_BLOQUE_INODO) {
        printf("ERROR: El fichero origen tiene demasiados bloques.\n");
        return 1;
    }

    /* Comprobar que los bloques del origen son validos. */
    for (i = 0; i < numero_bloques; ++i) {
        unsigned int bloque = inodo_origen->i_nbloque[i];

        if (bloque < PRIM_BLOQUE_DATOS ||
            bloque >= MAX_BLOQUES_PARTICION ||
            ext_bytemaps->bmap_bloques[bloque] == 0) {
            printf("ERROR: El fichero origen contiene un bloque no valido.\n");
            return 1;
        }
    }

    /* Buscar un inodo libre (los inodos 0, 1 y 2 estan reservados). */
    for (i = 3; i < MAX_INODOS; ++i) {
        if (ext_bytemaps->bmap_inodos[i] == 0) {
            numero_inodo_destino = (int)i;
            break;
        }
    }
    if (numero_inodo_destino < 0) {
        printf("ERROR: No hay inodos libres.\n");
        return 1;
    }

    /* Reservar previamente todos los bloques necesarios. */
    j = 0;
    for (i = PRIM_BLOQUE_DATOS;
         i < MAX_BLOQUES_PARTICION && j < numero_bloques; ++i) {
        if (ext_bytemaps->bmap_bloques[i] == 0) {
            bloques_libres[j++] = i;
        }
    }
    if (j != numero_bloques) {
        printf("ERROR: No hay suficientes bloques libres para copiar el fichero.\n");
        return 1;
    }

    /* Crear el inodo destino. */
    inodo_destino = &inodos->blq_inodos[numero_inodo_destino];
    inodo_destino->size_fichero = inodo_origen->size_fichero;
    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; ++i) {
        inodo_destino->i_nbloque[i] = NULL_BLOQUE;
    }

    /* Copiar los bloques de datos y actualizar los bytemaps. */
    for (i = 0; i < numero_bloques; ++i) {
        unsigned int bloque_origen = inodo_origen->i_nbloque[i];
        unsigned int bloque_destino = bloques_libres[i];
        unsigned int indice_origen = bloque_origen - PRIM_BLOQUE_DATOS;
        unsigned int indice_destino = bloque_destino - PRIM_BLOQUE_DATOS;

        memcpy(memdatos[indice_destino].dato,
               memdatos[indice_origen].dato, SIZE_BLOQUE);

        inodo_destino->i_nbloque[i] = (unsigned short int)bloque_destino;
        ext_bytemaps->bmap_bloques[bloque_destino] = 1;
        ext_superblock->s_free_blocks_count--;
    }

    ext_bytemaps->bmap_inodos[numero_inodo_destino] = 1;
    ext_superblock->s_free_inodes_count--;

    /* Añadir la nueva entrada al directorio. */
    memset(directorio[posicion_destino].dir_nfich, 0, LEN_NFICH);
    memcpy(directorio[posicion_destino].dir_nfich,
           nombredestino, strlen(nombredestino));
    directorio[posicion_destino].dir_inodo =
        (unsigned short int)numero_inodo_destino;

    printf("Fichero '%s' copiado correctamente como '%s'.\n",
           nombreorigen, nombredestino);
    return 0;
}

int Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio,
                             EXT_BLQ_INODOS *inodos, FILE *fich)
{
    if (fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(inodos, 1, sizeof(*inodos), fich) != sizeof(*inodos)) {
        printf("ERROR: No se pudo escribir la lista de inodos.\n");
        return 1;
    }
    if (fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(directorio, 1, sizeof(directorio[0]) * MAX_FICHEROS, fich) !=
            sizeof(directorio[0]) * MAX_FICHEROS) {
        printf("ERROR: No se pudo escribir el directorio.\n");
        return 1;
    }
    return 0;
}

int GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich)
{
    if (fseek(fich, SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(ext_bytemaps, 1, sizeof(*ext_bytemaps), fich) != sizeof(*ext_bytemaps)) {
        printf("ERROR: No se pudo escribir el bytemap.\n");
        return 1;
    }
    return 0;
}

int GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich)
{
    if (fseek(fich, 0, SEEK_SET) != 0 ||
        fwrite(ext_superblock, 1, sizeof(*ext_superblock), fich) != sizeof(*ext_superblock)) {
        printf("ERROR: No se pudo escribir el superbloque.\n");
        return 1;
    }
    return 0;
}

int GrabarDatos(EXT_DATOS *memdatos, FILE *fich)
{
    if (fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich) != MAX_BLOQUES_DATOS) {
        printf("ERROR: No se pudieron escribir los bloques de datos.\n");
        return 1;
    }
    return 0;
}


int main(void)
{
    char comando[LONGITUD_COMANDO];
    char orden[LONGITUD_COMANDO];
    char argumento1[LONGITUD_COMANDO];
    char argumento2[LONGITUD_COMANDO];

    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
    int grabardatos = 0;
    FILE *fent;
    size_t leidos;

    fent = fopen("particion.bin", "r+b");
    if (fent == NULL) {
        printf("ERROR: No se pudo abrir particion.bin.\n");
        return 1;
    }

    leidos = fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);
    if (leidos != MAX_BLOQUES_PARTICION) {
        printf("ERROR: No se pudieron leer los 100 bloques de la particion.\n");
        fclose(fent);
        return 1;
    }

    memcpy(&ext_superblock, &datosfich[0], sizeof(ext_superblock));
    memcpy(&ext_bytemaps, &datosfich[1], sizeof(ext_bytemaps));
    memcpy(&ext_blq_inodos, &datosfich[2], sizeof(ext_blq_inodos));
    memcpy(directorio, &datosfich[3],
           sizeof(directorio[0]) * MAX_FICHEROS);
    memcpy(memdatos, &datosfich[4],
           sizeof(memdatos[0]) * MAX_BLOQUES_DATOS);

    for (;;) {
        printf(">> ");
        fflush(stdout);

        if (fgets(comando, sizeof(comando), stdin) == NULL) {
            printf("\n");
            break;
        }

        if (ComprobarComando(comando, orden, argumento1, argumento2) != 0) {
            continue;
        }

        if (strcmp(orden, "info") == 0) {
            LeeSuperBloque(&ext_superblock);
        } else if (strcmp(orden, "bytemaps") == 0) {
            Printbytemaps(&ext_bytemaps);
        } else if (strcmp(orden, "dir") == 0) {
            Directorio(directorio, &ext_blq_inodos);
        } else if (strcmp(orden, "rename") == 0) {
            if (Renombrar(directorio, &ext_blq_inodos,
                          argumento1, argumento2) == 0) {
                grabardatos = 0;
            }
        } else if (strcmp(orden, "imprimir") == 0) {
            Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
        } else if (strcmp(orden, "remove") == 0) {
            if (Borrar(directorio, &ext_blq_inodos, &ext_bytemaps,
                       &ext_superblock, argumento1, fent) == 0) {
                grabardatos = 0;
            }
        } else if (strcmp(orden, "copy") == 0) {
            if (Copiar(directorio, &ext_blq_inodos, &ext_bytemaps,
                       &ext_superblock, memdatos, argumento1,
                       argumento2, fent) == 0) {
                grabardatos = 1;
            }
        } else if (strcmp(orden, "salir") == 0) {
            break;
        }

        if (grabardatos == 1) {
            GrabarDatos(memdatos, fent);
            grabardatos = 0;
        }
    }

    {
        int error_escritura = 0;

        if (Grabarinodosydirectorio(directorio, &ext_blq_inodos, fent) != 0)
            error_escritura = 1;
        if (GrabarByteMaps(&ext_bytemaps, fent) != 0)
            error_escritura = 1;
        if (GrabarSuperBloque(&ext_superblock, fent) != 0)
            error_escritura = 1;
        if (GrabarDatos(memdatos, fent) != 0)
            error_escritura = 1;
        if (fclose(fent) != 0) {
            printf("ERROR: No se pudo cerrar particion.bin correctamente.\n");
            error_escritura = 1;
        }
        return error_escritura;
    }
}
