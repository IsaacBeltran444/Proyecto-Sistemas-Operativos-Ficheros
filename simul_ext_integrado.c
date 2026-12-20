#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre);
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
int GuardarParticion(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
                     EXT_BYTE_MAPS *bytemaps, EXT_SIMPLE_SUPERBLOCK *superblock,
                     EXT_DATOS *memdatos, FILE *fich);

static void CopiarToken(char *destino, const char *origen)
{
    snprintf(destino, LONGITUD_COMANDO, "%s", origen);
}

static int ContarArgumentos(const char *entrada)
{
    int cuenta = 0;
    const char *p = entrada;

    while (*p != '\0') {
        while (*p != '\0' && isspace((unsigned char)*p)) ++p;
        if (*p == '\0') break;
        ++cuenta;
        while (*p != '\0' && !isspace((unsigned char)*p)) ++p;
    }
    return cuenta;
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1,
                     char *argumento2)
{
    char copia[LONGITUD_COMANDO];
    char *tokens[4] = {NULL, NULL, NULL, NULL};
    char *parte;
    int i = 0;
    int numero;

    snprintf(copia, sizeof(copia), "%s", strcomando);
    parte = strtok(copia, " \t\r\n");
    while (parte != NULL && i < 4) {
        tokens[i++] = parte;
        parte = strtok(NULL, " \t\r\n");
    }

    orden[0] = '\0';
    argumento1[0] = '\0';
    argumento2[0] = '\0';

    if (i == 0) {
        printf("ERROR: Introduzca un comando.\n");
        return 1;
    }

    CopiarToken(orden, tokens[0]);
    if (i > 1) CopiarToken(argumento1, tokens[1]);
    if (i > 2) CopiarToken(argumento2, tokens[2]);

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
        if (numero < 2) {
            printf("ERROR: El comando '%s' necesita un nombre.\n", orden);
            return 1;
        }

        if (numero > 2) {
            printf("ERROR: El comando '%s' solo admite un nombre.\n", orden);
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
    printf("Bytemap de bloques:\n");
    for (i = 0; i < MAX_BLOQUES_PARTICION; ++i)
        printf("%u ", ext_bytemaps->bmap_bloques[i]);
    printf("\nBytemap de inodos:\n");
    for (i = 0; i < MAX_INODOS; ++i)
        printf("%u ", ext_bytemaps->bmap_inodos[i]);
    printf("\n");
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombre)
{
    int i;
    (void)inodos;
    for (i = 0; i < MAX_FICHEROS; ++i) {
        if (directorio[i].dir_inodo != NULL_INODO &&
            strncmp(directorio[i].dir_nfich, nombre, LEN_NFICH) == 0)
            return (int)directorio[i].dir_inodo;
    }
    return -1;
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos)
{
    unsigned int i;
    (void)inodos;
    for (i = 0; i < MAX_FICHEROS; ++i) {
        if (directorio[i].dir_inodo != NULL_INODO)
            printf("%s\n", directorio[i].dir_nfich);
    }
}

/* Pendiente de implementar por Isidro. */
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
              char *nombreantiguo, char *nombrenuevo)
{
    (void)directorio; (void)inodos; (void)nombreantiguo; (void)nombrenuevo;
    printf("Comando rename pendiente de implementacion.\n");
    return 0;
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
                EXT_DATOS *memdatos, char *nombre)
    {
        int numInodo;
        EXT_SIMPLE_INODE *fichero;
        unsigned int tamano, copiados = 0;
        char texto[MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE + 1];
        int i;

        // Comprobar que el nombre no supera la longitud permitida
        if (strlen(nombre) >= LEN_NFICH) {
            printf("Error: nombre demasiado largo.\n");
            return 0;
        }

        // Buscar el fichero en el directorio
        numInodo = BuscaFich(directorio, inodos, nombre);

        if (numInodo < 3 || numInodo >= MAX_INODOS) {
        printf("Error: el fichero no existe.\n");
        return 0;
    }

    fichero = &inodos->blq_inodos[numInodo];
    tamano = fichero->size_fichero;
    if (tamano > MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE) {
        printf("Error: tamano de fichero no valido.\n");
        return 0;
    }

    for (i = 0; i < MAX_NUMS_BLOQUE_INODO && copiados < tamano; ++i) {
        unsigned int bloque = fichero->i_nbloque[i];
        unsigned int cantidad;

        if (bloque == NULL_BLOQUE) continue;
        if (bloque < PRIM_BLOQUE_DATOS || bloque >= MAX_BLOQUES_PARTICION) {
            printf("Error: bloque no valido.\n");
            return 0;
        }

        cantidad = tamano - copiados;
        if (cantidad > SIZE_BLOQUE) cantidad = SIZE_BLOQUE;
        memcpy(texto + copiados,
               memdatos[bloque - PRIM_BLOQUE_DATOS].dato, cantidad);
        copiados += cantidad;
    }

    if (copiados != tamano) {
        printf("Error: no se ha podido leer todo el fichero.\n");
        return 0;
    }

    texto[copiados] = '\0';
    if (tamano > 0) fwrite(texto, 1, tamano, stdout);
    putchar('\n');
    return 1;
}

/* Pendiente de implementar por Isidro. */
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre, FILE *fich)
{
    (void)directorio; (void)inodos; (void)ext_bytemaps;
    (void)ext_superblock; (void)nombre; (void)fich;
    printf("Comando remove pendiente de implementacion.\n");
    return 0;
}

int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,
           FILE *fich)
{
    int original = -1, nuevo = -1, hueco = -1;
    int disponibles[MAX_NUMS_BLOQUE_INODO];
    unsigned int necesarios = 0, encontrados = 0;
    int i;
    EXT_SIMPLE_INODE *ficheroOriginal, *ficheroNuevo;
    (void)fich;

    if (nombreorigen[0] == '\0' || nombredestino[0] == '\0' ||
        strlen(nombredestino) >= LEN_NFICH || strcmp(nombredestino, ".") == 0) {
        printf("Error: nombre no valido.\n");
        return 0;
    }

    for (i = 0; i < MAX_FICHEROS; ++i) {
        if (directorio[i].dir_inodo == NULL_INODO) {
            if (hueco == -1) hueco = i;
            continue;
        }
        if (strncmp(directorio[i].dir_nfich, nombreorigen, LEN_NFICH) == 0)
            original = directorio[i].dir_inodo;
        if (strncmp(directorio[i].dir_nfich, nombredestino, LEN_NFICH) == 0) {
            printf("Error: el fichero destino ya existe.\n");
            return 0;
        }
    }

    if (original < 3 || original >= MAX_INODOS ||
        ext_bytemaps->bmap_inodos[original] != 1) {
        printf("Error: fichero origen inexistente.\n");
        return 0;
    }

    for (i = 3; i < MAX_INODOS; ++i) {
        if (ext_bytemaps->bmap_inodos[i] == 0) { nuevo = i; break; }
    }
    if (nuevo == -1 || hueco == -1) {
        printf("Error: no hay espacio para otro fichero.\n");
        return 0;
    }

    ficheroOriginal = &inodos->blq_inodos[original];
    ficheroNuevo = &inodos->blq_inodos[nuevo];
    if (ficheroOriginal->size_fichero > MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE) {
        printf("Error: tamano del fichero origen no valido.\n");
        return 0;
    }

    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; ++i) {
        unsigned int bloque = ficheroOriginal->i_nbloque[i];
        if (bloque == NULL_BLOQUE) continue;
        if (bloque < PRIM_BLOQUE_DATOS || bloque >= MAX_BLOQUES_PARTICION ||
            ext_bytemaps->bmap_bloques[bloque] != 1) {
            printf("Error: bloque de origen no valido.\n");
            return 0;
        }
        ++necesarios;
    }

    for (i = PRIM_BLOQUE_DATOS;
         i < MAX_BLOQUES_PARTICION && encontrados < necesarios; ++i) {
        if (ext_bytemaps->bmap_bloques[i] == 0)
            disponibles[encontrados++] = i;
    }

    if (encontrados < necesarios ||
        ext_superblock->s_free_blocks_count < necesarios ||
        ext_superblock->s_free_inodes_count == 0) {
        printf("Error: espacio insuficiente.\n");
        return 0;
    }

    ficheroNuevo->size_fichero = ficheroOriginal->size_fichero;
    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; ++i)
        ficheroNuevo->i_nbloque[i] = NULL_BLOQUE;

    {
        unsigned int siguiente = 0;
        for (i = 0; i < MAX_NUMS_BLOQUE_INODO; ++i) {
            unsigned int bloqueActual = ficheroOriginal->i_nbloque[i];
            unsigned int bloqueNuevo;
            if (bloqueActual == NULL_BLOQUE) continue;
            bloqueNuevo = disponibles[siguiente++];
            memcpy(memdatos[bloqueNuevo - PRIM_BLOQUE_DATOS].dato,
                   memdatos[bloqueActual - PRIM_BLOQUE_DATOS].dato,
                   SIZE_BLOQUE);
            ficheroNuevo->i_nbloque[i] = (unsigned short int)bloqueNuevo;
            ext_bytemaps->bmap_bloques[bloqueNuevo] = 1;
        }
    }

    ext_superblock->s_free_blocks_count -= necesarios;
    ext_superblock->s_free_inodes_count--;
    ext_bytemaps->bmap_inodos[nuevo] = 1;
    snprintf(directorio[hueco].dir_nfich, LEN_NFICH, "%s", nombredestino);
    directorio[hueco].dir_inodo = (unsigned short int)nuevo;

    printf("Fichero copiado correctamente.\n");
    return 1;
}

int GuardarParticion(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
                     EXT_BYTE_MAPS *bytemaps, EXT_SIMPLE_SUPERBLOCK *superblock,
                     EXT_DATOS *memdatos, FILE *fich)
{
    if (fseek(fich, 0, SEEK_SET) != 0 ||
        fwrite(superblock, 1, sizeof(*superblock), fich) != sizeof(*superblock))
        return 0;
    if (fseek(fich, SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(bytemaps, 1, sizeof(*bytemaps), fich) != sizeof(*bytemaps))
        return 0;
    if (fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(inodos, 1, sizeof(*inodos), fich) != sizeof(*inodos))
        return 0;
    if (fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(directorio, 1, sizeof(*directorio) * MAX_FICHEROS, fich) !=
            sizeof(*directorio) * MAX_FICHEROS)
        return 0;
    if (fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich) != MAX_BLOQUES_DATOS)
        return 0;
    return fflush(fich) == 0;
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
    FILE *fent;
    size_t leidos;
    int cambios = 0;


    fent = fopen("particion.bin", "r+b");
    if (fent == NULL) {
        printf("ERROR: No se pudo abrir particion.bin.\n");
        return 1;
    }

    leidos = fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);
    if (leidos != MAX_BLOQUES_PARTICION) {
        printf("ERROR: No se pudieron leer todos los bloques de la particion.\n");
        fclose(fent);
        return 1;
    }

    memcpy(&ext_superblock, &datosfich[0], sizeof(ext_superblock));
    memcpy(&ext_bytemaps, &datosfich[1], sizeof(ext_bytemaps));
    memcpy(&ext_blq_inodos, &datosfich[2], sizeof(ext_blq_inodos));
    memcpy(directorio, &datosfich[3], sizeof(directorio));
    memcpy(memdatos, &datosfich[PRIM_BLOQUE_DATOS], sizeof(memdatos));

    for (;;) {
        printf(">> ");
        fflush(stdout);
        if (fgets(comando, sizeof(comando), stdin) == NULL) {
            printf("\n");
            break;
        }
        if (ComprobarComando(comando, orden, argumento1, argumento2) != 0)
            continue;

        if (strcmp(orden, "info") == 0) {
            LeeSuperBloque(&ext_superblock);
        } else if (strcmp(orden, "bytemaps") == 0) {
            Printbytemaps(&ext_bytemaps);
        } else if (strcmp(orden, "dir") == 0) {
            Directorio(directorio, &ext_blq_inodos);
        } else if (strcmp(orden, "imprimir") == 0) {
            Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
        } else if (strcmp(orden, "copy") == 0) {
            if (Copiar(directorio, &ext_blq_inodos, &ext_bytemaps,
                       &ext_superblock, memdatos, argumento1, argumento2, fent) == 1) {
                cambios = 1;
            }
        } else if (strcmp(orden, "rename") == 0) {
            if (Renombrar(directorio, &ext_blq_inodos,
                          argumento1, argumento2) == 1)
                cambios = 1;
        } else if (strcmp(orden, "remove") == 0) {
            if (Borrar(directorio, &ext_blq_inodos, &ext_bytemaps,
                       &ext_superblock, argumento1, fent) == 1)
                cambios = 1;
        } else if (strcmp(orden, "salir") == 0) {
            break;
        }

        if (cambios) {
            if (!GuardarParticion(directorio, &ext_blq_inodos, &ext_bytemaps,
                                  &ext_superblock, memdatos, fent)) {
                printf("ERROR: No se pudieron guardar los cambios en la particion.\n");
                fclose(fent);
                return 1;
            }
            cambios = 0;
        }
    }

    fclose(fent);
    return 0;
}
