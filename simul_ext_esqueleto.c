#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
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
           char *nombre,  FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);


int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps,
           EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen,
           char *nombredestino, FILE *fich)
{
    (void)fich; // La escritura se realiza desde main()

    int original = -1;
    int nuevo = -1;
    int hueco = -1;

    int disponibles[MAX_NUMS_BLOQUE_INODO];
    unsigned int necesarios = 0;
    unsigned int encontrados = 0;

    // Comprobar que los nombres son validos
    if (nombreorigen[0] == '\0' || nombredestino[0] == '\0' ||
        strlen(nombredestino) >= LEN_NFICH ||
        strcmp(nombredestino, ".") == 0)
    {
        printf("Error: nombre no valido.\n");
        return 0;
    }

    // Buscar el fichero original y una entrada libre
    for (int i = 1; i < MAX_FICHEROS; i++)
    {
        if (directorio[i].dir_inodo == NULL_INODO)
        {
            if (hueco == -1)
                hueco = i;
            continue;
        }

        if (strcmp(directorio[i].dir_nfich, nombreorigen) == 0)
            original = directorio[i].dir_inodo;

        if (strcmp(directorio[i].dir_nfich, nombredestino) == 0)
        {
            printf("Error: el fichero destino ya existe.\n");
            return 0;
        }
    }

    // Comprobar que existe el fichero original
    if (original < 3 || original >= MAX_INODOS ||
        ext_bytemaps->bmap_inodos[original] != 1)
    {
        printf("Error: fichero origen inexistente.\n");
        return 0;
    }

    // Buscar un inodo libre
    for (int i = 3; i < MAX_INODOS; i++)
    {
        if (ext_bytemaps->bmap_inodos[i] == 0)
        {
            nuevo = i;
            break;
        }
    }

    if (nuevo == -1 || hueco == -1)
    {
        printf("Error: no hay espacio para otro fichero.\n");
        return 0;
    }

    EXT_SIMPLE_INODE *ficheroOriginal =
        &inodos->blq_inodos[original];

    EXT_SIMPLE_INODE *ficheroNuevo =
        &inodos->blq_inodos[nuevo];

    // Contar los bloques que utiliza el original
    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++)
    {
        int bloque = ficheroOriginal->i_nbloque[i];

        if (bloque == NULL_BLOQUE)
            continue;

        if (bloque < PRIM_BLOQUE_DATOS ||
            bloque >= MAX_BLOQUES_PARTICION ||
            ext_bytemaps->bmap_bloques[bloque] != 1)
        {
            printf("Error: bloque de origen no valido.\n");
            return 0;
        }

        necesarios++;
    }

    // Buscar bloques libres
    for (int i = PRIM_BLOQUE_DATOS;
         i < MAX_BLOQUES_PARTICION && encontrados < necesarios; i++)
    {
        if (ext_bytemaps->bmap_bloques[i] == 0)
        {
            disponibles[encontrados] = i;
            encontrados++;
        }
    }

    if (encontrados < necesarios ||
        ext_superblock->s_free_blocks_count < necesarios ||
        ext_superblock->s_free_inodes_count == 0)
    {
        printf("Error: espacio insuficiente.\n");
        return 0;
    }

    // Preparar el nuevo inodo
    ficheroNuevo->size_fichero = ficheroOriginal->size_fichero;

    unsigned int siguiente = 0;

    for (int i = 0; i < MAX_NUMS_BLOQUE_INODO; i++)
    {
        ficheroNuevo->i_nbloque[i] = NULL_BLOQUE;

        int bloqueActual = ficheroOriginal->i_nbloque[i];

        if (bloqueActual == NULL_BLOQUE)
            continue;

        int bloqueNuevo = disponibles[siguiente++];

        // Copiar el contenido del bloque
        memcpy(
            memdatos[bloqueNuevo - PRIM_BLOQUE_DATOS].dato,
            memdatos[bloqueActual - PRIM_BLOQUE_DATOS].dato,
            SIZE_BLOQUE
        );

        ficheroNuevo->i_nbloque[i] = bloqueNuevo;
        ext_bytemaps->bmap_bloques[bloqueNuevo] = 1;
    }

    // Actualizar los contadores de espacio libre
    ext_superblock->s_free_blocks_count -= necesarios;
    ext_superblock->s_free_inodes_count--;

    // Marcar el nuevo inodo como ocupado
    ext_bytemaps->bmap_inodos[nuevo] = 1;

    // Registrar la copia en el directorio
    strcpy(directorio[hueco].dir_nfich, nombredestino);
    directorio[hueco].dir_inodo = nuevo;

    printf("Fichero copiado correctamente.\n");
    return 1;
}


int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
             EXT_DATOS *memdatos, char *nombre)
{
    int numInodo = -1;

    // 1. Buscar el fichero en el directorio
    for (int i = 1; i < MAX_FICHEROS; i++)
    {
        if (directorio[i].dir_inodo != NULL_INODO &&
            strcmp(directorio[i].dir_nfich, nombre) == 0)
        {
            numInodo = directorio[i].dir_inodo;
            break;
        }
    }

    // Comprobar que existe
    if (numInodo < 3 || numInodo >= MAX_INODOS)
    {
        printf("Error: el fichero no existe.\n");
        return 0;
    }

    // 2. Obtener el inodo del fichero
    EXT_SIMPLE_INODE *fichero = &inodos->blq_inodos[numInodo];

    unsigned int tamano = fichero->size_fichero;

    // Comprobar que el tamaño es válido
    if (tamano > MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE)
    {
        printf("Error: tamaño de fichero no válido.\n");
        return 0;
    }

    // 3. Reservar memoria para juntar los bloques
    char texto[MAX_NUMS_BLOQUE_INODO * SIZE_BLOQUE + 1];

    unsigned int copiados = 0;

    // Recorrer los bloques del inodo en su orden
    for (int i = 0;
         i < MAX_NUMS_BLOQUE_INODO && copiados < tamano;
         i++)
    {
        int bloque = fichero->i_nbloque[i];

        if (bloque == NULL_BLOQUE)
            break;

        if (bloque < PRIM_BLOQUE_DATOS ||
            bloque >= MAX_BLOQUES_PARTICION)
        {
            printf("Error: bloque no válido.\n");
            return 0;
        }

        unsigned int cantidad = tamano - copiados;

        if (cantidad > SIZE_BLOQUE)
            cantidad = SIZE_BLOQUE;

        // Copiar el contenido del bloque al texto
        memcpy(texto + copiados,
               memdatos[bloque - PRIM_BLOQUE_DATOS].dato,
               cantidad);

        copiados += cantidad;
    }

    // Comprobar que hemos leído todo el fichero
    if (copiados != tamano)
    {
        printf("Error: no se ha podido leer todo el fichero.\n");
        return 0;
    }

    // 4. Terminar la cadena e imprimirla
    texto[copiados] = '\0';

    puts(texto);

    return 1;
}



int main()
{
	 char comando[LONGITUD_COMANDO];
      char orden[LONGITUD_COMANDO];
      char argumento1[LONGITUD_COMANDO];
      char argumento2[LONGITUD_COMANDO];
	 
	 int i,j;
	 unsigned long int m;
     EXT_SIMPLE_SUPERBLOCK ext_superblock;
     EXT_BYTE_MAPS ext_bytemaps;
     EXT_BLQ_INODOS ext_blq_inodos;
     EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
     EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
     EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
     int entradadir;
     int grabardatos = 0;
     FILE *fent;
     
     // Lectura del fichero completo de una sola vez
     ...
     
     fent = fopen("particion.bin","r+b");
     fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);    
     
     
     memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
     memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], SIZE_BLOQUE);
     memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
     memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
     memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
     
     // Buce de tratamiento de comandos
     for (;;){
		 do {
		 printf (">> ");
		 fflush(stdin);
		 fgets(comando, LONGITUD_COMANDO, stdin);
		 } while (ComprobarComando(comando,orden,argumento1,argumento2) !=0);
	     if (strcmp(orden,"dir")==0) {
            Directorio(&directorio,&ext_blq_inodos);
            continue;
            }

         // Consultar los datos generales de la partición
         if (strcmp(orden, "info") == 0)
         {
            printf("Tamano de bloque: %u\n", ext_superblock.s_block_size);

            printf("Numero de inodos: %u\n", ext_superblock.s_inodes_count);
            printf("Inodos libres: %u\n", ext_superblock.s_free_inodes_count);

            printf("Numero de bloques: %u\n", ext_superblock.s_blocks_count);
            printf("Bloques libres: %u\n", ext_superblock.s_free_blocks_count);

            printf("Primer bloque de datos: %u\n",
                  ext_superblock.s_first_data_block);

            continue;
         }


         // Mostrar las posiciones libres y ocupadas
         if (strcmp(orden, "bytemaps") == 0)
         {
            int posicion = 0;

            printf("Bytemap de inodos:\n");

            while (posicion < MAX_INODOS)
            {
               printf("%u ", ext_bytemaps.bmap_inodos[posicion]);
               posicion++;
            }

            printf("\nBytemap de bloques:\n");

            // Mostrar todos los bloques de la particion
            posicion = 0;

            while (posicion < MAX_BLOQUES_PARTICION)
            {
               printf("%u ", ext_bytemaps.bmap_bloques[posicion]);
               posicion++;
            }

            printf("\n");
            continue;
         }

         if (strcmp(orden, "imprimir") == 0)
         {
            Imprimir(&directorio, &ext_blq_inodos,
                     memdatos, argumento1);
            continue;
         }

         if (strcmp(orden, "copy") == 0)
         {
            if (Copiar(&directorio, &ext_blq_inodos,
                        &ext_bytemaps, &ext_superblock,
                        memdatos, argumento1, argumento2, fent) == 0)
            {
               continue;
            }

            grabardatos = 1;
         }
         // Escritura de metadatos en comandos rename, remove, copy     
         Grabarinodosydirectorio(&directorio,&ext_blq_inodos,fent);
         GrabarByteMaps(&ext_bytemaps,fent);
         GrabarSuperBloque(&ext_superblock,fent);
         if (grabardatos)
           GrabarDatos(&memdatos,fent);
         grabardatos = 0;
         //Si el comando es salir se habrán escrito todos los metadatos
         //faltan los datos y cerrar
         if (strcmp(orden,"salir")==0){
            GrabarDatos(&memdatos,fent);
            fclose(fent);
            return 0;
         }
     }
}
