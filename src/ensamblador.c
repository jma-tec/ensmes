// ENSAMBLADOR MODULAR ESPAÑOL x86_64
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/mman.h>
#include <unistd.h>
#include "ensamblador.h"
#define MAX_ETIQUETAS 100
#define MAX_SALTOS_PENDIENTES 100
#define TAMANO_CABECERA 128 // 4+4+8+8*8+56 = 128 bytes
#define PAGINA 4096
#define MAX_RELOCACIONES 1024


// Alinea la posición del archivo a múltiplo de tamaño_pagina rellenando con ceros
void alinear_seccion(FILE *archivo_escritura, long tamano_pagina) {
    long posicion_actual = ftell(archivo_escritura);
    long resto = posicion_actual % tamano_pagina;
    if (resto != 0) {
        long padding = tamano_pagina - resto;
        for (long i = 0; i < padding; i++) {
            fputc(0x00, archivo_escritura);
        }
    }
}

typedef struct {
    char firma[4];
    int version;              // Cambia a 3
    long long entry_point;
    long offset_codigo;
    long tamano_codigo;
    long offset_datos;
    long tamano_datos;
    long offset_constantes;
    long tamano_constantes;
    long tamano_reservado;
    long tamano_heap_inicial;
    long offset_relocalizaciones;  // NUEVO
    long tamano_relocalizaciones;  // NUEVO
    char relleno[32];         // Reducido de 48 a 32 bytes
} CabeceraJMA;



typedef struct {
    uint32_t offset_en_codigo;   // Dónde está el campo de 4 bytes a parchear
    uint8_t  tipo_seccion;        // 0=datos, 1=constantes, 2=reservado
    uint32_t offset_en_seccion;  // Offset del destino dentro de su sección
} Relocacion;

int obtener_tamano_registro(const char *nombre) {
    if (strstr(nombre, "64") != NULL) return 64;
    if (strstr(nombre, "32") != NULL) return 32;
    if (strstr(nombre, "16") != NULL) return 16;
    if (strstr(nombre, "8") != NULL) return 8;
    return 0; // Error
}
// Convierte el nombre del registro en un número (0 a 15)
int obtener_id_registro(const char *nombre) {
    // Registros de 64 bits (clásicos)
    if (strcmp(nombre, "r_acumulador64") == 0) return 0; // RAX
    if (strcmp(nombre, "r_contador64") == 0) return 1;   // RCX
    if (strcmp(nombre, "r_datos64") == 0) return 2;      // RDX
    if (strcmp(nombre, "r_base64") == 0) return 3;       // RBX
    if (strcmp(nombre, "r_pila64") == 0) return 4;       // RSP
    if (strcmp(nombre, "r_puntero64") == 0) return 6;    // RSI  <-- AÑADIDO
    if (strcmp(nombre, "r_destino64") == 0) return 7;    // RDI

    // Registros de 64 bits (especiales)
    if (strcmp(nombre, "r8_64") == 0) return 8;
    if (strcmp(nombre, "r9_64") == 0) return 9;
    if (strcmp(nombre, "r10_64") == 0) return 10;
    if (strcmp(nombre, "r11_64") == 0) return 11;
    if (strcmp(nombre, "r12_64") == 0) return 12;
    if (strcmp(nombre, "r13_64") == 0) return 13;
    if (strcmp(nombre, "r14_64") == 0) return 14;
    if (strcmp(nombre, "r15_64") == 0) return 15;

    // Registros de 32 bits (clásicos)
    if (strcmp(nombre, "r_acumulador32") == 0) return 0; // EAX
    if (strcmp(nombre, "r_contador32") == 0) return 1;   // ECX
    if (strcmp(nombre, "r_datos32") == 0) return 2;      // EDX
    if (strcmp(nombre, "r_base32") == 0) return 3;       // EBX
    if (strcmp(nombre, "r_pila32") == 0) return 4;       // ESP  <-- AÑADIDO
    if (strcmp(nombre, "r_puntero32") == 0) return 6;    // ESI
    if (strcmp(nombre, "r_destino32") == 0) return 7;    // EDI

    // Registros de 32 bits (especiales)
    if (strcmp(nombre, "r8_32") == 0) return 8;
    if (strcmp(nombre, "r9_32") == 0) return 9;
    if (strcmp(nombre, "r10_32") == 0) return 10;
    if (strcmp(nombre, "r11_32") == 0) return 11;
    if (strcmp(nombre, "r12_32") == 0) return 12;
    if (strcmp(nombre, "r13_32") == 0) return 13;
    if (strcmp(nombre, "r14_32") == 0) return 14;
    if (strcmp(nombre, "r15_32") == 0) return 15;

    // Registros de 16 bits (clásicos)
    if (strcmp(nombre, "r_acumulador16") == 0) return 0; // AX
    if (strcmp(nombre, "r_contador16") == 0) return 1;   // CX
    if (strcmp(nombre, "r_datos16") == 0) return 2;      // DX
    if (strcmp(nombre, "r_base16") == 0) return 3;       // BX
    if (strcmp(nombre, "r_pila16") == 0) return 4;       // SP
    if (strcmp(nombre, "r_puntero16") == 0) return 6;    // SI
    if (strcmp(nombre, "r_destino16") == 0) return 7;    // DI

    // Registros de 16 bits (especiales)
    if (strcmp(nombre, "r8_16") == 0) return 8;
    if (strcmp(nombre, "r9_16") == 0) return 9;
    if (strcmp(nombre, "r10_16") == 0) return 10;
    if (strcmp(nombre, "r11_16") == 0) return 11;
    if (strcmp(nombre, "r12_16") == 0) return 12;
    if (strcmp(nombre, "r13_16") == 0) return 13;
    if (strcmp(nombre, "r14_16") == 0) return 14;
    if (strcmp(nombre, "r15_16") == 0) return 15;
    
    // Registros de 8 bits (clásicos)
    if (strcmp(nombre, "r_acumulador8") == 0) return 0; // AL
    if (strcmp(nombre, "r_contador8") == 0) return 1;   // CL
    if (strcmp(nombre, "r_datos8") == 0) return 2;      // DL
    if (strcmp(nombre, "r_base8") == 0) return 3;       // BL
    if (strcmp(nombre, "r_pila8") == 0) return 4;       // SPL
    if (strcmp(nombre, "r_puntero8") == 0) return 6;    // SIL
    if (strcmp(nombre, "r_destino8") == 0) return 7;    // DIL

    // Registros de 8 bits (especiales)
    if (strcmp(nombre, "r8_8") == 0) return 8;
    if (strcmp(nombre, "r9_8") == 0) return 9;
    if (strcmp(nombre, "r10_8") == 0) return 10;
    if (strcmp(nombre, "r11_8") == 0) return 11;
    if (strcmp(nombre, "r12_8") == 0) return 12;
    if (strcmp(nombre, "r13_8") == 0) return 13;
    if (strcmp(nombre, "r14_8") == 0) return 14;
    if (strcmp(nombre, "r15_8") == 0) return 15;

    // Si no lo encuentra, devuelve -1 (error)
    return -1; 
}

int obtener_id_registro_vectorial(const char *nombre) {
    // REGISTROS VECTORIALES DE 128 BITS
    if (strcmp(nombre, "xmm0_128") == 0) return 0;
    if (strcmp(nombre, "xmm1_128") == 0) return 1;
    if (strcmp(nombre, "xmm2_128") == 0) return 2;
    if (strcmp(nombre, "xmm3_128") == 0) return 3;
    if (strcmp(nombre, "xmm4_128") == 0) return 4;
    if (strcmp(nombre, "xmm5_128") == 0) return 5;
    if (strcmp(nombre, "xmm6_128") == 0) return 6;
    if (strcmp(nombre, "xmm7_128") == 0) return 7;
    if (strcmp(nombre, "xmm8_128") == 0) return 8;
    if (strcmp(nombre, "xmm9_128") == 0) return 9;
    if (strcmp(nombre, "xmm10_128") == 0) return 10;
    if (strcmp(nombre, "xmm11_128") == 0) return 11;
    if (strcmp(nombre, "xmm12_128") == 0) return 12;
    if (strcmp(nombre, "xmm13_128") == 0) return 13;
    if (strcmp(nombre, "xmm14_128") == 0) return 14;
    if (strcmp(nombre, "xmm15_128") == 0) return 15;
    // REGISTROS VECTORIALES DE 256 BITS
    if (strcmp(nombre, "ymm0_256") == 0) return 0;
    if (strcmp(nombre, "ymm1_256") == 0) return 1;
    if (strcmp(nombre, "ymm2_256") == 0) return 2;
    if (strcmp(nombre, "ymm3_256") == 0) return 3;
    if (strcmp(nombre, "ymm4_256") == 0) return 4;
    if (strcmp(nombre, "ymm5_256") == 0) return 5;
    if (strcmp(nombre, "ymm6_256") == 0) return 6;
    if (strcmp(nombre, "ymm7_256") == 0) return 7;
    if (strcmp(nombre, "ymm8_256") == 0) return 8;
    if (strcmp(nombre, "ymm9_256") == 0) return 9;
    if (strcmp(nombre, "ymm10_256") == 0) return 10;
    if (strcmp(nombre, "ymm11_256") == 0) return 11;
    if (strcmp(nombre, "ymm12_256") == 0) return 12;
    if (strcmp(nombre, "ymm13_256") == 0) return 13;
    if (strcmp(nombre, "ymm14_256") == 0) return 14;
    if (strcmp(nombre, "ymm15_256") == 0) return 15;
    return -1;
}

typedef struct {
    char nombre_etiqueta[50];
    long posicion_hueco; // Dónde están los 4 bytes a rellenar
} SaltoPendiente;

SaltoPendiente saltos_pendientes[MAX_SALTOS_PENDIENTES];
int num_saltos_pendientes = 0;

typedef struct {
    char nombre[50];
    long posicion;
    int seccion;
} Etiqueta;

Etiqueta tabla_etiquetas[MAX_ETIQUETAS];
int num_etiquetas = 0;

void imprimir_numero(int num, FILE *archivo_escritura)
{
    char buffer[70] ;
    int i ;
}

void ensamblador_archivo(FILE *archivo_lectura, FILE *archivo_escritura) 
{
    Relocacion tabla_reloc[MAX_RELOCACIONES];
    int num_relocaciones = 0;
    int es_64 ;
    int seccion_actual = 3; // Por defecto: codigo
    int en_seccion_datos ;
    int heap_ptr_inyectado = 0;
    int num_linea = 0;
    int num_errores = 0;
    char linea[1500] ;      // Buffer para leer cada línea
    char linea_original[1500];
    char *token ;           // Declarar puntero para instrucción sin operando
    char *token_registros ; // Declarar puntero para los registros
    char *token_numero ;    // Declarar puntero para los inmediatos
    char *token_tercero;
    long offset_virtual_reservado = 0; // Para rastrear etiquetas en .reservado sin escribir ceros
    long offset_codigo = -1;
    long offset_datos = -1;
    long offset_constantes = -1;
    long tamano_reservado = 0;
    // Escribir el hueco de 80 bytes para la cabecera
    for (int i = 0; i < TAMANO_CABECERA; i++) {
        fputc(0x00, archivo_escritura);
    }

    while(fgets(linea, 1500, archivo_lectura) != NULL) {
        num_linea++;
        es_64 = 0; // <--- VITAL: Reiniciar la bandera en cada línea
        
        strcpy(linea_original, linea);   // guarda la línea INTACTA (con comas/espacios)

        // Ignorar líneas de comentarios (#) y líneas vacías
        char *primera_letra = linea;
        while (*primera_letra == ' ' || *primera_letra == '\t') primera_letra++;
        if (*primera_letra == '#' || *primera_letra == '\n' || *primera_letra == '\0') {
            continue;
        }

        // 1. Tokenización de la línea
        // Cortamos el texto en espacios, comas y saltos de linea
        token = strtok(linea, " ,\n#") ;
        token_numero = strtok(NULL, " ,\n") ;
        token_registros = strtok(NULL, " ,\n") ;
        token_tercero = strtok(NULL, " ,\t\n\r") ;

        // AÑADE ESTO (evita el segfault):
        if (token == NULL) continue;
        if (token_numero == NULL) token_numero = "";
        if (token_registros == NULL) token_registros = "";
        if (token_tercero == NULL) token_tercero = ""; // Seguridad por si acaso
        
        if (token == NULL) {
            continue; // Si la línea está vacía, saltamos a la siguiente
        }

        // VALIDACIÓN: ¿Es una instrucción/directiva conocida?
    int es_valido = 0;
    
    // Directivas de sección
    if (strcmp(token, ".datos") == 0 || strcmp(token, ".constantes") == 0 || 
        strcmp(token, ".reservado") == 0 || strcmp(token, ".codigo") == 0) es_valido = 1;
    
    // Directivas de datos
    else if (strcmp(token, "definir_byte") == 0 || strcmp(token, "definir_palabra") == 0 ||
             strcmp(token, "definir_doble") == 0 || strcmp(token, "definir_cuadruple") == 0 ||
             strcmp(token, "definir_flotante") == 0 || strcmp(token, "definir_vectflot") == 0 ||
             strcmp(token, "definir_vectflot256") == 0) es_valido = 1;
    
    // Directivas de reserva
    else if (strcmp(token, "reservar_byte") == 0 || strcmp(token, "reservar_palabra") == 0 ||
             strcmp(token, "reservar_doble") == 0 || strcmp(token, "reservar_cuadruple") == 0 ||
             strcmp(token, "reservar_flotante") == 0 || strcmp(token, "reservar_vectflot") == 0 ||
             strcmp(token, "reservar_vectflot256") == 0) es_valido = 1;
    
    // Instrucciones
    else if (strcmp(token, "pausa") == 0 || strcmp(token, "volver") == 0 ||
             strcmp(token, "empujar") == 0 || strcmp(token, "sacar") == 0 ||
             strcmp(token, "terminar") == 0 || strcmp(token, "interrumpir") == 0 ||
             strcmp(token, "saltar") == 0 || strcmp(token, "saltar_si_igual") == 0 ||
             strcmp(token, "saltar_si_distinto") == 0 || strcmp(token, "saltar_si_mayor") == 0 ||
             strcmp(token, "saltar_si_menor") == 0 || strcmp(token, "saltar_si_mayor_o_igual") == 0 ||
             strcmp(token, "saltar_si_menor_o_igual") == 0 || strcmp(token, "llamar") == 0 ||
             strcmp(token, "cargar_direccion") == 0 || strcmp(token, "cargar") == 0 ||
             strcmp(token, "guardar") == 0 || strcmp(token, "guardar_puntero") == 0 ||
             strcmp(token, "cargar_doble_puntero") == 0 || strcmp(token, "guardar_byte_puntero") == 0 ||
             strcmp(token, "guardar_doble_puntero") == 0 || strcmp(token, "guardar_indirecto") == 0 ||
             strcmp(token, "desplazar_derecha") == 0 || strcmp(token, "desplazar_izquierda") == 0 ||
             strcmp(token, "y") == 0 || strcmp(token, "o") == 0 || strcmp(token, "sumar") == 0 ||
             strcmp(token, "o_exclusivo") == 0 || strcmp(token, "copiar") == 0 ||
             strcmp(token, "restar") == 0 || strcmp(token, "comparar") == 0 ||
             strcmp(token, "multiplicar") == 0 || strcmp(token, "dividir") == 0 ||
             strcmp(token, "copiar_vector") == 0 || strcmp(token, "cargar_vector") == 0 ||
             strcmp(token, "mezclar_vector") == 0 || strcmp(token, "guardar_vector") == 0 ||
             strcmp(token, "sumar_vector") == 0 || strcmp(token, "restar_vector") == 0 ||
             strcmp(token, "multiplicar_vector") == 0 || strcmp(token, "dividir_vector") == 0 ||
             strcmp(token, "y_vector") == 0 || strcmp(token, "o_vector") == 0 ||
             strcmp(token, "o_exclusivo_vector") == 0 || strcmp(token, "mezclar_vect256") == 0 ||
             strcmp(token, "vdividir_vector") == 0 || strcmp(token, "vsqrt_vector") == 0 ||
             strcmp(token, "comparar_vectigu") == 0 || strcmp(token, "comparar_vectmen") == 0 ||
             strcmp(token, "comparar_vectormenigu") == 0 || strcmp(token, "comparar_vectordist") == 0 ||
             strcmp(token, "vrestar_vector") == 0 || strcmp(token, "vsumar_vector") == 0 ||
             strcmp(token, "vcargar_vector") == 0 || strcmp(token, "vguardar_vector") == 0 ||
             strcmp(token, "vmultiplicar_vector") == 0 || strcmp(token, "vfma_vector") == 0 ||
             strcmp(token, "copiar_vector") == 0 || strcmp(token, "imprimir") == 0 ||
             strcmp(token, "convert_flotent") == 0 || strcmp(token, "vmax_vector") == 0 ||
             strcmp(token, "vmin_vector") == 0 ||
             strcmp(token, "replicar_escalar") == 0) es_valido = 1;
    // Registros
    // === VALIDADOR DE REGISTROS ===
if (es_valido && token != NULL) {
    int error_registro = 0;  // ← Variable separada
    
    // Validar primer operando (token_numero) - Registro origen
    if (token_numero != NULL && token_numero[0] != '\0') {
        if (strncmp(token_numero, "r_", 2) == 0 || strncmp(token_numero, "xmm", 3) == 0 || strncmp(token_numero, "ymm", 3) == 0) {
            if (obtener_id_registro(token_numero) == -1 && obtener_id_registro_vectorial(token_numero) == -1) {
                fprintf(stderr, "ERROR [Línea %d]: Registro origen desconocido '%s'\n", num_linea, token_numero);
                num_errores++;
                error_registro = 1;  // ← No toques es_valido
            }
        }
    }
    
    // Validar segundo operando (token_registros) - Registro destino
    if (token_registros != NULL && token_registros[0] != '\0') {
        if (strncmp(token_registros, "r_", 2) == 0 || strncmp(token_registros, "xmm", 3) == 0 || strncmp(token_registros, "ymm", 3) == 0) {
            if (obtener_id_registro(token_registros) == -1 && obtener_id_registro_vectorial(token_registros) == -1) {
                fprintf(stderr, "ERROR [Línea %d]: Registro destino desconocido '%s'\n", num_linea, token_registros);
                num_errores++;
                error_registro = 1;  // ← No toques es_valido
            }
        }
    }
    
    // Validar tercer operando (token_tercero) - Solo para instrucciones especiales que usan 3 operandos
    if (strcmp(token, "replicar_escalar") == 0 && token_tercero != NULL && token_tercero[0] != '\0') {
        if (strncmp(token_tercero, "ymm", 3) != 0) {
            fprintf(stderr, "ERROR [Línea %d]: 'replicar_escalar' solo soporta registros de 256 bits (ymm), no '%s'\n", num_linea, token_tercero);
            num_errores++;
            error_registro = 1;
        } else if (obtener_id_registro_vectorial(token_tercero) == -1) {
            fprintf(stderr, "ERROR [Línea %d]: Registro vectorial desconocido '%s'\n", num_linea, token_tercero);
            num_errores++;
            error_registro = 1;
        }
    }
    else if (strcmp(token, "mezclar_vect256") == 0 && token_tercero != NULL && token_tercero[0] != '\0') {
        // Verificar que sea un número válido (patrón de mezcla 0-255)
        char *endptr;
        long patron = strtol(token_tercero, &endptr, 10);
            if (*endptr != '\0' || patron < 0 || patron > 255) {
                fprintf(stderr, "ERROR [Línea %d]: 'mezclar_vect256' requiere un patrón numérico (0-255), no '%s' \n", num_linea, token_tercero);
                num_errores++;
                error_registro = 1;
            }
    }
    else if (strcmp(token, "mezclar_vector") == 0 && token_tercero != NULL && token_tercero[0] != '\0') {
        // Verificar que sea un número válido (patrón de mezcla 0-255)
        char *endptr;
        long patron = strtol(token_tercero, &endptr, 10);
            if (*endptr != '\0' || patron < 0 || patron > 255) {
                fprintf(stderr, "ERROR [Línea %d]: 'mezclar_vector_256' requiere un patrón numérico (0-255), no '%s'\n", num_linea, token_tercero);
                num_errores++;
                error_registro = 1;
            }
    }
}
// === FIN VALIDADOR ===

if (token != NULL && token[strlen(token) - 1] == ':') {
    token[strlen(token) - 1] = '\0';

    // 1. Guardamos la etiqueta con su sección y posición
    if (num_etiquetas < MAX_ETIQUETAS) {
        strcpy(tabla_etiquetas[num_etiquetas].nombre, token);
        tabla_etiquetas[num_etiquetas].seccion = seccion_actual;
        if (seccion_actual == 2) {
            // .reservado: posición = offset virtual (no se escribe al disco)
            tabla_etiquetas[num_etiquetas].posicion = offset_virtual_reservado;
        } else {
            // .datos/.constantes/.codigo: posición = offset absoluto en archivo
            fflush(archivo_escritura);
            tabla_etiquetas[num_etiquetas].posicion = ftell(archivo_escritura);
        }
        num_etiquetas++;
    }

    // 2. RESOLVER SALTOS PENDIENTES
    for (int i = 0; i < num_saltos_pendientes; i++) {
        if (saltos_pendientes[i].posicion_hueco != -1 &&
            strcmp(saltos_pendientes[i].nombre_etiqueta, token) == 0) {

            int seccion_destino = tabla_etiquetas[num_etiquetas - 1].seccion;
            long posicion_destino = tabla_etiquetas[num_etiquetas - 1].posicion;

            // Convertir posición absoluta a offset RELATIVO a la sección destino
            long offset_en_seccion;
            if (seccion_destino == 0)      offset_en_seccion = posicion_destino - offset_datos;
            else if (seccion_destino == 1) offset_en_seccion = posicion_destino - offset_constantes;
            else if (seccion_destino == 2) offset_en_seccion = posicion_destino; // ya es virtual
            else                           offset_en_seccion = 0; // codigo, no se usa

            fseek(archivo_escritura, saltos_pendientes[i].posicion_hueco, SEEK_SET);

            if (seccion_destino != 3) {
                // Referencia cruzada: registrar relocalización y escribir 0
                if (num_relocaciones < MAX_RELOCACIONES) {
                    tabla_reloc[num_relocaciones].offset_en_codigo = saltos_pendientes[i].posicion_hueco - offset_codigo;
                    tabla_reloc[num_relocaciones].tipo_seccion = seccion_destino;
                    tabla_reloc[num_relocaciones].offset_en_seccion = offset_en_seccion;
                    num_relocaciones++;
                }
                int cero = 0;
                fwrite(&cero, sizeof(int), 1, archivo_escritura);
            } else {
                // Misma sección (.codigo): distancia RIP normal
                long pos_instruccion_final = saltos_pendientes[i].posicion_hueco + 4;
                int distancia = (int)(posicion_destino - pos_instruccion_final);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            }

            fseek(archivo_escritura, 0, SEEK_END);
            saltos_pendientes[i].posicion_hueco = -1;
        }
    }

    continue;
}

        

if (strcmp(token, ".datos") == 0) {
    seccion_actual = 0;
    en_seccion_datos = 1;
    if (offset_datos == -1) offset_datos = ftell(archivo_escritura);
    continue;
}
else if (strcmp(token, ".constantes") == 0) {
    if (en_seccion_datos && !heap_ptr_inyectado) {
        if (num_etiquetas < MAX_ETIQUETAS) {
            strcpy(tabla_etiquetas[num_etiquetas].nombre, "__heap_ptr__");
            tabla_etiquetas[num_etiquetas].posicion = ftell(archivo_escritura);
            tabla_etiquetas[num_etiquetas].seccion = 0; // Es parte de datos
            num_etiquetas++;
        }
        for (int i = 0; i < 8; i++) fputc(0x00, archivo_escritura);
        heap_ptr_inyectado = 1;
    }
    seccion_actual = 1;
    en_seccion_datos = 1;
    if (offset_constantes == -1) offset_constantes = ftell(archivo_escritura);
    continue;
}
else if (strcmp(token, ".reservado") == 0) {
    if (en_seccion_datos && !heap_ptr_inyectado) {
        if (num_etiquetas < MAX_ETIQUETAS) {
            strcpy(tabla_etiquetas[num_etiquetas].nombre, "__heap_ptr__");
            tabla_etiquetas[num_etiquetas].posicion = ftell(archivo_escritura);
            tabla_etiquetas[num_etiquetas].seccion = 0;
            num_etiquetas++;
        }
        for (int i = 0; i < 8; i++) fputc(0x00, archivo_escritura);
        heap_ptr_inyectado = 1;
    }
    seccion_actual = 2; // RESERVADO
    en_seccion_datos = 1;
    continue;
}
else if (strcmp(token, ".codigo") == 0) {
    if (en_seccion_datos && !heap_ptr_inyectado) {
        if (num_etiquetas < MAX_ETIQUETAS) {
            strcpy(tabla_etiquetas[num_etiquetas].nombre, "__heap_ptr__");
            tabla_etiquetas[num_etiquetas].posicion = ftell(archivo_escritura);
            tabla_etiquetas[num_etiquetas].seccion = 0;
            num_etiquetas++;
        }
        for (int i = 0; i < 8; i++) fputc(0x00, archivo_escritura);
        heap_ptr_inyectado = 1;
    }
    seccion_actual = 3; // CODIGO
    en_seccion_datos = 0;
    if (offset_codigo == -1) offset_codigo = ftell(archivo_escritura);
    continue;
}
        // DIRECTIVAS DE DATOS
        else if (strcmp(token, "definir_byte") == 0) {
            int valor = atoi(token_numero);
            fputc(valor, archivo_escritura);
            continue;
        }
        else if (strcmp(token, "definir_palabra") == 0) {
            short valor = (short)atoi(token_numero);
            fwrite(&valor, sizeof(short), 1, archivo_escritura);
            continue;
        }
        else if (strcmp(token, "definir_doble") == 0) {
            int valor = atoi(token_numero);
            fwrite(&valor, sizeof(int), 1, archivo_escritura);
            continue;
        }
        else if (strcmp(token, "definir_cuadruple") == 0) {
            long long valor = atoll(token_numero);
            fwrite(&valor, sizeof(long long), 1, archivo_escritura);
            continue;
        }
        else if (strcmp(token, "definir_flotante") == 0) {
            float valor = strtof(token_numero, NULL);
            fwrite(&valor, sizeof(float), 1, archivo_escritura);
            continue;
        }
        else if (strcmp(token, "definir_vectflot") == 0) {
            // Escribir el PRIMER float (token_numero)
            float primer_valor = strtof(token_numero, NULL);
            fwrite(&primer_valor, sizeof(float), 1, archivo_escritura);
    
            // Escribir los siguientes floats
            char *pos = strstr(linea_original, token_numero);
            if (pos != NULL) {
                pos += strlen(token_numero);
                while (*pos != '\0' && *pos != '\n') {
                    while (*pos == ' ' || *pos == ',' || *pos == '\t') pos++;
                    if (*pos == '\0' || *pos == '\n' || *pos == '#') break;
                    char *endptr;
                    float valor = strtof(pos, &endptr);
                    if (endptr == pos) break;
                    fwrite(&valor, sizeof(float), 1, archivo_escritura);
                    pos = endptr;
                }
            }
            continue;
        }
        else if (strcmp(token, "definir_vectflot256") == 0) {
            // Escribir el PRIMER float (token_numero)
            float primer_valor = strtof(token_numero, NULL);
            fwrite(&primer_valor, sizeof(float), 1, archivo_escritura);
    
            // Escribir los siguientes 7 floats
            char *pos = strstr(linea_original, token_numero);
            if (pos != NULL) {
                    pos += strlen(token_numero);
                while (*pos != '\0' && *pos != '\n') {
                    while (*pos == ' ' || *pos == ',' || *pos == '\t') pos++;
                    if (*pos == '\0' || *pos == '\n' || *pos == '#') break;
                    char *endptr;
                    float valor = strtof(pos, &endptr);
                    if (endptr == pos) break;
                    fwrite(&valor, sizeof(float), 1, archivo_escritura);
                    pos = endptr;
                }
            }
            continue;
        }
else if (strcmp(token, "reservar_byte") == 0) {
    int cantidad = atoi(token_numero);
    offset_virtual_reservado += cantidad;
    tamano_reservado += cantidad;
    continue;
}
else if (strcmp(token, "reservar_palabra") == 0) {
    int cantidad = atoi(token_numero);
    offset_virtual_reservado += cantidad * 2;
    tamano_reservado += cantidad * 2;
    continue;
}
else if (strcmp(token, "reservar_doble") == 0) {
    int cantidad = atoi(token_numero);
    offset_virtual_reservado += cantidad * 4;
    tamano_reservado += cantidad * 4;
    continue;
}
else if (strcmp(token, "reservar_cuadruple") == 0) {
    int cantidad = atoi(token_numero);
    offset_virtual_reservado += cantidad * 8;
    tamano_reservado += cantidad * 8;
    continue;
}
else if (strcmp(token, "reservar_flotante") == 0) {
    int cantidad = atoi(token_numero);
    offset_virtual_reservado += cantidad * 4;
    tamano_reservado += cantidad * 4;
    continue;
}
else if (strcmp(token, "reservar_vectflot") == 0) {
    int cantidad = atoi(token_numero);
    offset_virtual_reservado += cantidad * 4;
    tamano_reservado += cantidad * 4;
    continue;
}
else if (strcmp(token, "reservar_vectflot256") == 0) {
    int cantidad = atoi(token_numero);
    offset_virtual_reservado += cantidad * 32; 
    tamano_reservado += cantidad * 32;
    continue;
}
        // 4. INSTRUCCIONES
        if(strcmp(token, "pausa") == 0) {
            fputc(0x90, archivo_escritura) ;
        } 
        else if(strcmp(token, "volver") == 0) {
            fputc(0xC3, archivo_escritura) ;
        }
        else if(strcmp(token, "empujar") == 0) {
            int id_reg = obtener_id_registro(token_numero);
            int tam_reg = obtener_tamano_registro(token_numero);

            // PUSH no soporta registros de 8 bits (los rechazamos silenciosamente)
            if (id_reg != -1 && tam_reg != 0 && tam_reg != 8) {
                int rex = 0x40;
                if (tam_reg == 64) rex |= 0x08; // REX.W
                if (id_reg >= 8) rex |= 0x01;   // REX.B

                if (tam_reg == 16) fputc(0x66, archivo_escritura); // Prefijo de 16 bits
                if (rex != 0x40) fputc(rex, archivo_escritura);    // Prefijo REX

                fputc(0x50 + (id_reg & 7), archivo_escritura);     // Opcode PUSH
            }
        }
        
        else if(strcmp(token, "sacar") == 0) {
            int id_reg = obtener_id_registro(token_numero);
            int tam_reg = obtener_tamano_registro(token_numero);

            // POP no soporta registros de 8 bits
            if (id_reg != -1 && tam_reg != 0 && tam_reg != 8) {
                int rex = 0x40;
                if (tam_reg == 64) rex |= 0x08; // REX.W
                if (id_reg >= 8) rex |= 0x01;   // REX.B

                if (tam_reg == 16) fputc(0x66, archivo_escritura); // Prefijo de 16 bits
                if (rex != 0x40) fputc(rex, archivo_escritura);    // Prefijo REX

                fputc(0x58 + (id_reg & 7), archivo_escritura);     // Opcode POP
            }
        }
        else if(strcmp(token, "terminar") == 0) {
            fputc(0xB8, archivo_escritura) ; fputc(0x3C, archivo_escritura) ; fputc(0x00, archivo_escritura) ; fputc(0x00, archivo_escritura) ; fputc(0x00, archivo_escritura) ;
            fputc(0xBF, archivo_escritura) ; fputc(0x00, archivo_escritura) ; fputc(0x00, archivo_escritura) ; fputc(0x00, archivo_escritura) ; fputc(0x00, archivo_escritura) ;
            fputc(0x0F, archivo_escritura) ; fputc(0x05, archivo_escritura) ;
        }

        else if(strcmp(token, "interrumpir") == 0) {
            fputc(0x0F, archivo_escritura);
            fputc(0x05, archivo_escritura);
        }
        else if(strcmp(token, "saltar") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0xE9, archivo_escritura);
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            }
            else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "saltar_si_igual") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0x0F, archivo_escritura); 
            fputc(0x84, archivo_escritura); // Opcode JE rel32 (32 bits)
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "saltar_si_distinto") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0x0F, archivo_escritura); 
            fputc(0x85, archivo_escritura); // Opcode JNE rel32 (32 bits)
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "saltar_si_mayor") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0x0F, archivo_escritura); fputc(0x8F, archivo_escritura); // Opcode JG rel32
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "saltar_si_menor") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0x0F, archivo_escritura); fputc(0x8C, archivo_escritura); // Opcode JL rel32
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "saltar_si_mayor_o_igual") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0x0F, archivo_escritura); fputc(0x8D, archivo_escritura); // Opcode JGE rel32
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "saltar_si_menor_o_igual") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0x0F, archivo_escritura); fputc(0x8E, archivo_escritura); // Opcode JLE rel32
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "llamar") == 0) {
            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            fputc(0xE8, archivo_escritura); // Opcode CALL
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
else if(strcmp(token, "cargar_direccion") == 0) {
    // 1. Buscar la etiqueta en la tabla para obtener su sección y posición
    int idx_etiqueta = -1;
    for (int i = 0; i < num_etiquetas; i++) {
        if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
            idx_etiqueta = i;
            break;
        }
    }
    
    // 2. Determinar los 3 bytes del opcode del registro (exactamente como lo tenías)
    unsigned char b1 = 0, b2 = 0, b3 = 0;
    if(strcmp(token_registros, "r_acumulador64") == 0)      { b1=0x48; b2=0x8D; b3=0x05; }
    else if(strcmp(token_registros, "r_base64") == 0)       { b1=0x48; b2=0x8D; b3=0x1D; }
    else if(strcmp(token_registros, "r_puntero64") == 0)    { b1=0x48; b2=0x8D; b3=0x35; }
    else if(strcmp(token_registros, "r_destino64") == 0)    { b1=0x48; b2=0x8D; b3=0x3D; }
    else if(strcmp(token_registros, "r_contador64") == 0)   { b1=0x48; b2=0x8D; b3=0x0D; }
    else if(strcmp(token_registros, "r_datos64") == 0)      { b1=0x48; b2=0x8D; b3=0x15; }
    else if(strcmp(token_registros, "r8_64") == 0)          { b1=0x4C; b2=0x8D; b3=0x05; }
    else if(strcmp(token_registros, "r9_64") == 0)          { b1=0x4C; b2=0x8D; b3=0x0D; }
    else if(strcmp(token_registros, "r10_64") == 0)         { b1=0x4C; b2=0x8D; b3=0x15; }
    else if(strcmp(token_registros, "r11_64") == 0)         { b1=0x4C; b2=0x8D; b3=0x1D; }
    else if(strcmp(token_registros, "r12_64") == 0)         { b1=0x4C; b2=0x8D; b3=0x25; }
    else if(strcmp(token_registros, "r13_64") == 0)         { b1=0x4C; b2=0x8D; b3=0x2D; }
    else if(strcmp(token_registros, "r14_64") == 0)         { b1=0x4C; b2=0x8D; b3=0x35; }
    else if(strcmp(token_registros, "r15_64") == 0)         { b1=0x4C; b2=0x8D; b3=0x3D; }
    else { continue; }

    fputc(b1, archivo_escritura);
    fputc(b2, archivo_escritura);
    fputc(b3, archivo_escritura);

    // 3. Lógica de Relocalización vs Distancia Normal
    if (idx_etiqueta != -1) {
        int seccion_destino = tabla_etiquetas[idx_etiqueta].seccion;
        long posicion_destino = tabla_etiquetas[idx_etiqueta].posicion;

        // Calcular offset RELATIVO a la sección destino
        long offset_en_seccion = 0;
        if (seccion_destino == 0) {
            offset_en_seccion = posicion_destino - offset_datos;
        } else if (seccion_destino == 1) {
            offset_en_seccion = posicion_destino - offset_constantes;
        } else if (seccion_destino == 2) {
            offset_en_seccion = posicion_destino; // Ya es offset virtual en .reservado
        }

        if (seccion_destino != 3) { // Si NO es código (3), crear relocalización
            if (num_relocaciones < MAX_RELOCACIONES) {
                tabla_reloc[num_relocaciones].offset_en_codigo = ftell(archivo_escritura) - offset_codigo;
                tabla_reloc[num_relocaciones].tipo_seccion = seccion_destino;
                tabla_reloc[num_relocaciones].offset_en_seccion = offset_en_seccion;
                num_relocaciones++;
            }
            // Escribir 0 como placeholder (el loader lo calculará en tiempo de ejecución)
            int cero = 0;
            fwrite(&cero, sizeof(int), 1, archivo_escritura);
        } else {
            // MISMA SECCIÓN (.codigo): Calcular distancia RIP-relative normal
            fflush(archivo_escritura);
            long posicion_actual = ftell(archivo_escritura) + 4; // +4 por el int que vamos a escribir
            int distancia = (int)(posicion_destino - posicion_actual);
            fwrite(&distancia, sizeof(int), 1, archivo_escritura);
        }
    } else {
        // ETIQUETA NO DEFINIDA AÚN (Forward reference)
        // Se resolverá en el bucle de saltos_pendientes al final
        if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
            strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, token_numero);
            saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
            num_saltos_pendientes++;
        }
        int hueco = 0;
        fwrite(&hueco, sizeof(int), 1, archivo_escritura);
    }
}
        else if(strcmp(token, "cargar") == 0) {
            char nombre_etiqueta[50];
            strcpy(nombre_etiqueta, token_numero);
            
            int es_indirecto = 0;
            if (nombre_etiqueta[0] == '[') {
                memmove(nombre_etiqueta, nombre_etiqueta + 1, strlen(nombre_etiqueta));
                nombre_etiqueta[strlen(nombre_etiqueta) - 1] = '\0';
                es_indirecto = 1;
            } else if (strncmp(nombre_etiqueta, "r_", 2) == 0) {
                // Si no tiene corchetes pero es un registro, asumimos que es acceso indirecto
                es_indirecto = 1;
            }
            if (es_indirecto) {
                // --- LÓGICA DE MEMORIA INDIRECTA MATEMÁTICA ---
                char base_reg[50] = "";
                long offset = 0;
                char *mas = strchr(nombre_etiqueta, '+');
                char *menos = strchr(nombre_etiqueta, '-');

                if (mas != NULL) {
                    *mas = '\0';
                    strcpy(base_reg, nombre_etiqueta);
                    offset = atoi(mas + 1);
                } else if (menos != NULL) {
                    *menos = '\0';
                    strcpy(base_reg, nombre_etiqueta);
                    offset = -atoi(menos + 1);
                } else {
                    strcpy(base_reg, nombre_etiqueta);
                }

                int id_destino = obtener_id_registro(token_registros);
                int id_base = obtener_id_registro(base_reg);
                int tam_destino = obtener_tamano_registro(token_registros);

                if (id_destino != -1 && id_base != -1) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08; // REX.W
                    if (id_destino >= 8) rex |= 0x04;    // REX.R
                    if (id_base >= 8) rex |= 0x01;       // REX.B

                    if (tam_destino == 16) fputc(0x66, archivo_escritura);
                    if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura);

                    // Opcode: 0x8A para 8 bits, 0x8B para el resto
                    int opcode = (tam_destino == 8) ? 0x8A : 0x8B;
                    fputc(opcode, archivo_escritura);

                    // Cálculo del ModR/M y SIB
                    int mod = 0;
                    if (offset != 0) mod = 0x80; // Usar desplazamiento de 32 bits
                    else if ((id_base & 7) == 5) mod = 0x40; // RBP o R13 sin offset necesitan disp8=0

                    int rm = id_base & 7;
                    int reg = id_destino & 7;

                    if (rm == 4) { // RSP o R12 requieren byte SIB
                        fputc(mod | (reg << 3) | 4, archivo_escritura);
                        fputc(0x24, archivo_escritura); // SIB: Scale=0, Index=4 (none), Base=4 (RSP)
                    } else {
                        fputc(mod | (reg << 3) | rm, archivo_escritura);
                    }

                    if (mod == 0x80) {
                        fwrite(&offset, sizeof(int), 1, archivo_escritura);
                    } else if (mod == 0x40) {
                        fputc(0x00, archivo_escritura); // disp8 = 0
                    }
                }
            }
             else {
                // --- LÓGICA DE ETIQUETAS (RIP-relative) ---
                long posicion_destino = -1;
                for (int i = 0; i < num_etiquetas; i++) {
                    if (strcmp(tabla_etiquetas[i].nombre, nombre_etiqueta) == 0) {
                        posicion_destino = tabla_etiquetas[i].posicion;
                        break;
                    }
                }
                
                if(strcmp(token_registros, "r_acumulador64") == 0) {
                    fputc(0x48, archivo_escritura); fputc(0x8B, archivo_escritura); fputc(0x05, archivo_escritura);
                } else if(strcmp(token_registros, "r_base64") == 0) {
                    fputc(0x48, archivo_escritura); fputc(0x8B, archivo_escritura); fputc(0x1D, archivo_escritura);
                }
                
                if (posicion_destino != -1) {
                    long posicion_actual = ftell(archivo_escritura) + 4;
                    int distancia = (int)(posicion_destino - posicion_actual);
                    fwrite(&distancia, sizeof(int), 1, archivo_escritura);
                } else {
                    if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                        strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, nombre_etiqueta);
                        saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                        num_saltos_pendientes++;
                    }
                    int hueco = 0;
                    fwrite(&hueco, sizeof(int), 1, archivo_escritura);
                }
            }
        }
        else if(strcmp(token, "guardar") == 0) {
            char nombre_etiqueta[50];
            strcpy(nombre_etiqueta, token_registros);
            if (nombre_etiqueta[0] == '[') {
                memmove(nombre_etiqueta, nombre_etiqueta + 1, strlen(nombre_etiqueta));
                nombre_etiqueta[strlen(nombre_etiqueta) - 1] = '\0';
            }

            long posicion_destino = -1;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, nombre_etiqueta) == 0) {
                    posicion_destino = tabla_etiquetas[i].posicion;
                    break;
                }
            }
            
            if(strcmp(token_numero, "r_acumulador64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0x05, archivo_escritura);
            } else if(strcmp(token_numero, "r_base64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0x1D, archivo_escritura);
            }
            
            if (posicion_destino != -1) {
                long posicion_actual = ftell(archivo_escritura) + 4;
                int distancia = (int)(posicion_destino - posicion_actual);
                fwrite(&distancia, sizeof(int), 1, archivo_escritura);
            } else {
                if (num_saltos_pendientes < MAX_SALTOS_PENDIENTES) {
                    strcpy(saltos_pendientes[num_saltos_pendientes].nombre_etiqueta, nombre_etiqueta);
                    saltos_pendientes[num_saltos_pendientes].posicion_hueco = ftell(archivo_escritura);
                    num_saltos_pendientes++;
                }
                int hueco = 0;
                fwrite(&hueco, sizeof(int), 1, archivo_escritura);
            }
        }
        else if(strcmp(token, "guardar_puntero") == 0) {
            char reg_dir[50];
            strcpy(reg_dir, token_registros);
            if (reg_dir[0] == '[') {
                memmove(reg_dir, reg_dir + 1, strlen(reg_dir));
                reg_dir[strlen(reg_dir) - 1] = '\0';
            }

            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(reg_dir, '+');
            char *menos = strchr(reg_dir, '-');

            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, reg_dir); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, reg_dir); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, reg_dir);
            }

            int id_origen = obtener_id_registro(token_numero);
            int id_base = obtener_id_registro(base_reg);
            int tam_origen = obtener_tamano_registro(token_numero);

            if (id_origen != -1 && id_base != -1) {
                int rex = 0x40;
                if (tam_origen == 64) rex |= 0x08; // REX.W
                if (id_origen >= 8) rex |= 0x04;   // REX.R
                if (id_base >= 8) rex |= 0x01;     // REX.B

                if (tam_origen == 16) fputc(0x66, archivo_escritura);
                if (rex != 0x40 || tam_origen == 8) fputc(rex, archivo_escritura);

                // Opcode: 0x88 para 8 bits, 0x89 para el resto
                int opcode = (tam_origen == 8) ? 0x88 : 0x89;
                fputc(opcode, archivo_escritura);

                // Cálculo del ModR/M y SIB
                int mod = 0;
                if (offset != 0) mod = 0x80; // Usar desplazamiento de 32 bits
                else if ((id_base & 7) == 5) mod = 0x40; // RBP o R13 sin offset necesitan disp8=0

                int rm = id_base & 7;
                int reg = id_origen & 7;

                if (rm == 4) { // RSP o R12 requieren byte SIB
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); // SIB: Scale=0, Index=4 (none), Base=4 (RSP)
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }

                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura); // disp8 = 0
                }
            }
        }
        
        else if(strcmp(token, "cargar_doble_puntero") == 0) {
            char reg_dir[50];
            strcpy(reg_dir, token_numero); // Aquí está la memoria [r_base64+4]
            if (reg_dir[0] == '[') {
                memmove(reg_dir, reg_dir + 1, strlen(reg_dir));
                reg_dir[strlen(reg_dir) - 1] = '\0';
            }
            
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(reg_dir, '+');
            char *menos = strchr(reg_dir, '-');

            if (mas != NULL) { *mas = '\0'; strcpy(base_reg, reg_dir); offset = atoi(mas + 1); }
            else if (menos != NULL) { *menos = '\0'; strcpy(base_reg, reg_dir); offset = -atoi(menos + 1); }
            else { strcpy(base_reg, reg_dir); }
            
            int modrm = 0;

            // Base: r_acumulador64 (RAX)
            if(strcmp(base_reg, "r_acumulador64") == 0) {
                if(strcmp(token_registros, "r_acumulador32") == 0) modrm = 0x00;
                else if(strcmp(token_registros, "r_contador32") == 0) modrm = 0x08;
                else if(strcmp(token_registros, "r_datos32") == 0) modrm = 0x10;
                else if(strcmp(token_registros, "r_base32") == 0) modrm = 0x18;
                else if(strcmp(token_registros, "r_puntero32") == 0) modrm = 0x30;
                else if(strcmp(token_registros, "r_destino32") == 0) modrm = 0x38;
            }
            // Base: r_contador64 (RCX)
            else if(strcmp(base_reg, "r_contador64") == 0) {
                if(strcmp(token_registros, "r_acumulador32") == 0) modrm = 0x01;
                else if(strcmp(token_registros, "r_contador32") == 0) modrm = 0x09;
                else if(strcmp(token_registros, "r_datos32") == 0) modrm = 0x11;
                else if(strcmp(token_registros, "r_base32") == 0) modrm = 0x19;
                else if(strcmp(token_registros, "r_puntero32") == 0) modrm = 0x31;
                else if(strcmp(token_registros, "r_destino32") == 0) modrm = 0x39;
            }
            // Base: r_datos64 (RDX)
            else if(strcmp(base_reg, "r_datos64") == 0) {
                if(strcmp(token_registros, "r_acumulador32") == 0) modrm = 0x02;
                else if(strcmp(token_registros, "r_contador32") == 0) modrm = 0x0A;
                else if(strcmp(token_registros, "r_datos32") == 0) modrm = 0x12;
                else if(strcmp(token_registros, "r_base32") == 0) modrm = 0x1A;
                else if(strcmp(token_registros, "r_puntero32") == 0) modrm = 0x32;
                else if(strcmp(token_registros, "r_destino32") == 0) modrm = 0x3A;
            }
            // Base: r_base64 (RBX)
            else if(strcmp(base_reg, "r_base64") == 0) {
                if(strcmp(token_registros, "r_acumulador32") == 0) modrm = 0x03;
                else if(strcmp(token_registros, "r_contador32") == 0) modrm = 0x0B;
                else if(strcmp(token_registros, "r_datos32") == 0) modrm = 0x13;
                else if(strcmp(token_registros, "r_base32") == 0) modrm = 0x1B;
                else if(strcmp(token_registros, "r_puntero32") == 0) modrm = 0x33;
                else if(strcmp(token_registros, "r_destino32") == 0) modrm = 0x3B;
            }
            // Base: r_puntero64 (RSI)
            else if(strcmp(base_reg, "r_puntero64") == 0) {
                if(strcmp(token_registros, "r_acumulador32") == 0) modrm = 0x06;
                else if(strcmp(token_registros, "r_contador32") == 0) modrm = 0x0E;
                else if(strcmp(token_registros, "r_datos32") == 0) modrm = 0x16;
                else if(strcmp(token_registros, "r_base32") == 0) modrm = 0x1E;
                else if(strcmp(token_registros, "r_puntero32") == 0) modrm = 0x36;
                else if(strcmp(token_registros, "r_destino32") == 0) modrm = 0x3E;
            }
            // Base: r_destino64 (RDI)
            else if(strcmp(base_reg, "r_destino64") == 0) {
                if(strcmp(token_registros, "r_acumulador32") == 0) modrm = 0x07;
                else if(strcmp(token_registros, "r_contador32") == 0) modrm = 0x0F;
                else if(strcmp(token_registros, "r_datos32") == 0) modrm = 0x17;
                else if(strcmp(token_registros, "r_base32") == 0) modrm = 0x1F;
                else if(strcmp(token_registros, "r_puntero32") == 0) modrm = 0x37;
                else if(strcmp(token_registros, "r_destino32") == 0) modrm = 0x3F;
            }

            if (modrm != 0 || strcmp(base_reg, "r_acumulador64") == 0) {
                fputc(0x8B, archivo_escritura); // Opcode MOV r32, r/m32
                if (offset != 0) {
                    fputc(modrm | 0x80, archivo_escritura);
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else {
                    fputc(modrm, archivo_escritura);
                }
            }
        }
                else if(strcmp(token, "guardar_byte_puntero") == 0) {
            char reg_dir[50];
            strcpy(reg_dir, token_registros);
            if (reg_dir[0] == '[') {
                memmove(reg_dir, reg_dir + 1, strlen(reg_dir));
                reg_dir[strlen(reg_dir) - 1] = '\0';
            }

            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(reg_dir, '+');
            char *menos = strchr(reg_dir, '-');

            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, reg_dir); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, reg_dir); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, reg_dir);
            }

            int id_origen = obtener_id_registro(token_numero);
            int id_base = obtener_id_registro(base_reg);

            if (id_origen != -1 && id_base != -1) {
                int rex = 0x40;
                if (id_origen >= 8) rex |= 0x04;   // REX.R
                if (id_base >= 8) rex |= 0x01;     // REX.B

                if (rex != 0x40) fputc(rex, archivo_escritura);

                fputc(0x88, archivo_escritura); // Opcode: MOV r/m8, r8

                int mod = 0;
                if (offset != 0) mod = 0x80; 
                else if ((id_base & 7) == 5) mod = 0x40; 

                int rm = id_base & 7;
                int reg = id_origen & 7;

                if (rm == 4) { 
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); 
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }

                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
            }
        }
        else if(strcmp(token, "guardar_doble_puntero") == 0) {
            char reg_dir[50];
            strcpy(reg_dir, token_registros);
            if (reg_dir[0] == '[') {
                memmove(reg_dir, reg_dir + 1, strlen(reg_dir));
                reg_dir[strlen(reg_dir) - 1] = '\0';
            }

            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(reg_dir, '+');
            char *menos = strchr(reg_dir, '-');

            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, reg_dir); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, reg_dir); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, reg_dir);
            }

            int id_origen = obtener_id_registro(token_numero);
            int id_base = obtener_id_registro(base_reg);

            if (id_origen != -1 && id_base != -1) {
                int rex = 0x40;
                if (id_origen >= 8) rex |= 0x04;   // REX.R
                if (id_base >= 8) rex |= 0x01;     // REX.B

                if (rex != 0x40) fputc(rex, archivo_escritura);

                fputc(0x89, archivo_escritura); // Opcode: MOV r/m32, r32

                int mod = 0;
                if (offset != 0) mod = 0x80; 
                else if ((id_base & 7) == 5) mod = 0x40; 

                int rm = id_base & 7;
                int reg = id_origen & 7;

                if (rm == 4) { 
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); 
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }

                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
            }
        }
        else if(strcmp(token, "guardar_indirecto") == 0) {
            char reg_dir[50];
            strcpy(reg_dir, token_registros);
            if (reg_dir[0] == '[') {
                memmove(reg_dir, reg_dir + 1, strlen(reg_dir));
                reg_dir[strlen(reg_dir) - 1] = '\0';
            }

            int id_origen = obtener_id_registro(token_numero);
            int id_base = obtener_id_registro(reg_dir);

            if (id_origen != -1 && id_base != -1) {
                int rex = 0x48; // REX.W activado por defecto (64 bits)
                if (id_origen >= 8) rex |= 0x04;   // REX.R
                if (id_base >= 8) rex |= 0x01;     // REX.B

                fputc(rex, archivo_escritura);
                fputc(0x89, archivo_escritura); // Opcode: MOV r/m64, r64

                int mod = 0;
                if ((id_base & 7) == 5) mod = 0x40; // RBP o R13 sin offset necesitan disp8=0

                int rm = id_base & 7;
                int reg = id_origen & 7;

                if (rm == 4) { 
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); 
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }

                if (mod == 0x40) fputc(0x00, archivo_escritura);
            }
        }
        else if(strcmp(token, "desplazar_derecha") == 0) {
            if (isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // MODO INMEDIATO (Manual y auditable)
                int num = atoi(token_numero);

                // 8 BITS (C0 /5 ib)
                if(strcmp(token_registros, "r_acumulador8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila8") == 0) { fputc(0x40, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero8") == 0) { fputc(0x40, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino8") == 0) { fputc(0x40, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // 16 BITS (66 C1 /5 ib)
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // 32 BITS (C1 /5 ib)
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xEF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // 64 BITS (48 C1 /5 ib)
                else if(strcmp(token_registros, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xEF, archivo_escritura); }

                fputc(num, archivo_escritura);
            }
            else {
                // MODO REGISTRO A REGISTRO (Atajo Matemático - Solo CL)
                if (strcmp(token_numero, "r_contador8") == 0) {
                    int id_destino = obtener_id_registro(token_registros);
                    int tam_destino = obtener_tamano_registro(token_registros);
                    if (id_destino != -1 && tam_destino != 0) {
                        int rex = 0x40;
                        if (tam_destino == 64) rex |= 0x08;
                        if (id_destino >= 8) rex |= 0x01;

                        if (tam_destino == 16) fputc(0x66, archivo_escritura);
                        if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura);

                        int opcode = (tam_destino == 8) ? 0xD2 : 0xD3;
                        fputc(opcode, archivo_escritura);

                        int modrm = 0xC0 | (5 << 3) | (id_destino & 7); // /5 para SHR
                        fputc(modrm, archivo_escritura);
                    }
                }
            }
        }
        else if(strcmp(token, "desplazar_izquierda") == 0) {
            if (isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // MODO INMEDIATO (Manual y auditable)
                int num = atoi(token_numero);

                // 8 BITS (C0 /4 ib)
                if(strcmp(token_registros, "r_acumulador8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base8") == 0) { fputc(0xC0, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila8") == 0) { fputc(0x40, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero8") == 0) { fputc(0x40, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino8") == 0) { fputc(0x40, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_8") == 0) { fputc(0x41, archivo_escritura); fputc(0xC0, archivo_escritura); fputc(0xE7, archivo_escritura); }

                // 16 BITS (66 C1 /4 ib)
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE7, archivo_escritura); }

                // 32 BITS (C1 /4 ib)
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0xC1, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x41, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE7, archivo_escritura); }

                // 64 BITS (48 C1 /4 ib)
                else if(strcmp(token_registros, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_64") == 0) { fputc(0x49, archivo_escritura); fputc(0xC1, archivo_escritura); fputc(0xE7, archivo_escritura); }

                fputc(num, archivo_escritura);
            }
            else {
                // MODO REGISTRO A REGISTRO (Atajo Matemático - Solo CL)
                if (strcmp(token_numero, "r_contador8") == 0) {
                    int id_destino = obtener_id_registro(token_registros);
                    int tam_destino = obtener_tamano_registro(token_registros);
                    if (id_destino != -1 && tam_destino != 0) {
                        int rex = 0x40;
                        if (tam_destino == 64) rex |= 0x08;
                        if (id_destino >= 8) rex |= 0x01;

                        if (tam_destino == 16) fputc(0x66, archivo_escritura);
                        if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura);

                        int opcode = (tam_destino == 8) ? 0xD2 : 0xD3;
                        fputc(opcode, archivo_escritura);

                        int modrm = 0xC0 | (4 << 3) | (id_destino & 7); // /4 para SHL
                        fputc(modrm, archivo_escritura);
                    }
                }
            }
        }
        else if(strcmp(token, "y") == 0) {
            
            // --- ATAJO MATEMÁTICO (REGISTRO A REGISTRO) ---
            if (!isdigit(token_numero[0])) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                if (id_origen != -1 && id_destino != -1 && tam_origen == tam_destino) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08; // REX.W
                    if (id_origen >= 8) rex |= 0x04;    // REX.R (origen)
                    if (id_destino >= 8) rex |= 0x01;   // REX.B (destino)

                    int opcode = (tam_destino == 8) ? 0x20 : 0x21;
                    int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);

                    if (tam_destino == 16) fputc(0x66, archivo_escritura); 
                    if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura); 
                    
                    fputc(opcode, archivo_escritura);
                    fputc(modrm, archivo_escritura);
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---
            
            if(isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // MODO INMEDIATO
                if(strcmp(token_registros, "r_acumulador8") == 0) { fputc(0x24, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador8") == 0) { fputc(0x80, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos8") == 0) { fputc(0x80, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base8") == 0) { fputc(0x80, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE7, archivo_escritura); }

                // 16 BITS (66 81 /4 iw)
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x25, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE7, archivo_escritura); }

                // 32 BITS (81 /4 id)
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0x25, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0x81, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0x81, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0x81, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0x81, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0x81, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0x81, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE7, archivo_escritura); }

                // 64 BITS (48 81 /4 id)
                else if(strcmp(token_registros, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x25, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE7, archivo_escritura); }

                // Escribir el inmediato con el tamaño correcto
                int tam = obtener_tamano_registro(token_registros);
                int numero = atoi(token_numero);
                if (tam == 8) { fputc(numero, archivo_escritura); }
                else if (tam == 16) { short n = (short)numero; fwrite(&n, sizeof(short), 1, archivo_escritura); }
                else { fwrite(&numero, sizeof(int), 1, archivo_escritura); }
            }
            else {
                // MODO REGISTRO A REGISTRO
                char *token_origen = token_numero;
                char *token_destino = token_registros;
                
                if(strcmp(token_destino, "r_acumulador64") == 0) {
                    if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD8, archivo_escritura); }
                    else if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC0, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC8, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD0, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF0, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF8, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xE0, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_base64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC3, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xDB, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xCB, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD3, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF3, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xFB, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xE3, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_contador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC1, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD9, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC9, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD1, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF1, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF9, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xE1, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_datos64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC2, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xDA, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xCA, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD2, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF2, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xFA, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xE2, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_puntero64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC6, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xDE, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xCE, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD6, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF6, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xFE, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xE6, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_destino64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC7, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xDF, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xCF, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD7, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF7, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xFF, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xE7, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_pila64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xC4, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xDC, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xCC, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xD4, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xF4, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xFC, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x21, archivo_escritura); fputc(0xE4, archivo_escritura); }
                }
            }
        }
        else if(strcmp(token, "o") == 0) {
            // --- ATAJO MATEMÁTICO (REGISTRO A REGISTRO) ---
            if (!isdigit(token_numero[0])) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                if (id_origen != -1 && id_destino != -1 && tam_origen == tam_destino) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08;
                    if (id_origen >= 8) rex |= 0x04;
                    if (id_destino >= 8) rex |= 0x01;

                    int opcode = (tam_destino == 8) ? 0x08 : 0x09;
                    int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);

                    if (tam_destino == 16) fputc(0x66, archivo_escritura); 
                    if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura); 
                    
                    fputc(opcode, archivo_escritura);
                    fputc(modrm, archivo_escritura);
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---


            if(isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // MODO INMEDIATO
                // 8 BITS (80 /1 ib)
                if(strcmp(token_registros, "r_acumulador8") == 0) { fputc(0x0C, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador8") == 0) { fputc(0x80, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos8") == 0) { fputc(0x80, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base8") == 0) { fputc(0x80, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCD, archivo_escritura); }
                else if(strcmp(token_registros, "r14_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xCF, archivo_escritura); }

                // 16 BITS (66 81 /1 iw)
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x0D, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCD, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCF, archivo_escritura); }

                // 32 BITS (81 /1 id)
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0x0D, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0x81, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0x81, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0x81, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0x81, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0x81, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0x81, archivo_escritura); fputc(0xCF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCD, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCF, archivo_escritura); }

                // 64 BITS (48 81 /1 id)
                else if(strcmp(token_registros, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x0D, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCF, archivo_escritura); }
                else if(strcmp(token_registros, "r8_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCD, archivo_escritura); }
                else if(strcmp(token_registros, "r14_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xCF, archivo_escritura); }

                int tam = obtener_tamano_registro(token_registros);
                int numero = atoi(token_numero);
                if (tam == 8) { fputc(numero, archivo_escritura); }
                else if (tam == 16) { short n = (short)numero; fwrite(&n, sizeof(short), 1, archivo_escritura); }
                else { fwrite(&numero, sizeof(int), 1, archivo_escritura); }
            }
            else {
                // MODO REGISTRO A REGISTRO
                char *token_origen = token_numero;
                char *token_destino = token_registros;
                
                if(strcmp(token_destino, "r_acumulador64") == 0) {
                    if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD8, archivo_escritura); }
                    else if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC0, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC8, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD0, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF0, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF8, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xE0, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_base64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC3, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xDB, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xCB, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD3, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF3, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xFB, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xE3, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_contador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC1, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD9, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC9, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD1, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF1, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF9, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xE1, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_datos64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC2, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xDA, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xCA, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD2, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF2, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xFA, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xE2, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_puntero64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC6, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xDE, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xCE, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD6, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF6, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xFE, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xE6, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_destino64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC7, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xDF, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xCF, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD7, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF7, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xFF, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xE7, archivo_escritura); }
                }
                else if(strcmp(token_destino, "r_pila64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xC4, archivo_escritura); }
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xDC, archivo_escritura); }
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xCC, archivo_escritura); }
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xD4, archivo_escritura); }
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xF4, archivo_escritura); }
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xFC, archivo_escritura); }
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x09, archivo_escritura); fputc(0xE4, archivo_escritura); }
                }
            }
        }
        else if(strcmp(token, "sumar") == 0) {
            
            // --- ATAJO MATEMÁTICO PARA REGISTROS NUEVOS (SUMAR) ---
            if (!isdigit(token_numero[0])) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                // Solo actuamos si ambos registros son válidos y del mismo tamaño
                if (id_origen != -1 && id_destino != -1 && tam_origen == tam_destino) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08; // REX.W
                    if (id_origen >= 8) rex |= 0x04; // REX.R
                    if (id_destino >= 8) rex |= 0x01; // REX.B

                    // ModR/M: Reg = Origen, R/M = Destino
                    int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);
                    
                    // Opcode: 0x00 para 8 bits, 0x01 para 16/32/64 bits
                    int opcode = (tam_destino == 8) ? 0x00 : 0x01;

                    // Prefijo de 16 bits
                    if (tam_destino == 16) fputc(0x66, archivo_escritura); 
                    
                    // Prefijo REX (obligatorio si es de 8 bits, aunque sean clásicos como SPL)
                    if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura); 
                    
                    fputc(opcode, archivo_escritura);
                    fputc(modrm, archivo_escritura);
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---
            
            if(isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // MODO INMEDIATO
                // Registros clasicos de 8 bits
                if(strcmp(token_registros, "r_acumulador8") == 0) { 
                    fputc(0x04, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_base8") == 0) { 
                    fputc(0x80, archivo_escritura); fputc(0xC3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_contador8") == 0) { 
                    fputc(0x80, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_datos8") == 0) { 
                    fputc(0x80, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_pila8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_puntero8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_destino8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }

                // Registros especiales de 8 bits
                else if(strcmp(token_registros, "r8_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC5, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }

                // --- REGISTROS CLÁSICOS DE 16 BITS ---
                else if(strcmp(token_registros, "r_acumulador16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x05, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_base16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_contador16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_datos16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_pila16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_puntero16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_destino16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }
                // Registros especiales de 16 bits
                else if(strcmp(token_registros, "r8_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC5, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }
                // Registros de 32 bits clasicos
                if(strcmp(token_registros, "r_acumulador32") == 0) {
                    fputc(0x05, archivo_escritura) ;
                }
                else if(strcmp(token_registros, "r_base32") == 0) {
                    fputc(0x81, archivo_escritura) ;
                    fputc(0xC3, archivo_escritura) ;
                }
                else if(strcmp(token_registros, "r_contador32") == 0) { 
                    fputc(0x81, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_datos32") == 0) { 
                    fputc(0x81, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_pila32") == 0) { 
                    fputc(0x81, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_puntero32") == 0) { 
                    fputc(0x81, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_destino32") == 0) { 
                    fputc(0x81, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }
                // --- REGISTROS ESPECIALES DE 32 BITS (INMEDIATO SUMAR) ---
                else if(strcmp(token_registros, "r8_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC5, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }
                // Registros de 64 bits clasicos
                else if(strcmp(token_registros, "r_base64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xC3, archivo_escritura) ; 
                    es_64 = 1 ;
                }
                else if(strcmp(token_registros, "r_acumulador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x05, archivo_escritura) ;
                    es_64 = 1 ;
                }
                else if(strcmp(token_registros, "r_contador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xC1, archivo_escritura) ; // ADD RCX, imm32
                }
                else if(strcmp(token_registros, "r_datos64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xC2, archivo_escritura) ; // ADD RDX, imm32
                }
                else if(strcmp(token_registros, "r_puntero64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xC6, archivo_escritura) ; // ADD RSI, imm32
                }
                else if(strcmp(token_registros, "r_destino64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xC7, archivo_escritura) ; // ADD RDI, imm32
                }
                else if(strcmp(token_registros, "r_pila64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xC4, archivo_escritura) ; // ADD RSP, imm32
                }
                // Registros de 64 bits especiales
                else if(strcmp(token_registros, "r8_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC5, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }
                int numero = atoi(token_numero) ;
                fwrite(&numero, sizeof(int), 1, archivo_escritura) ;
            }
            else {
                // MODO REGISTRO A REGISTRO
                char *token_origen = token_numero;
                char *token_destino = token_registros;
                
                if(strcmp(token_destino, "r_acumulador64") == 0) {
                    if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD8, archivo_escritura); } // ADD RAX, RBX
                    else if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC0, archivo_escritura); } // ADD RAX, RAX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC8, archivo_escritura); } // ADD RAX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD0, archivo_escritura); } // ADD RAX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF0, archivo_escritura); } // ADD RAX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF8, archivo_escritura); } // ADD RAX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xE0, archivo_escritura); } // ADD RAX, RSP
                }
                else if(strcmp(token_destino, "r_base64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC3, archivo_escritura); } // ADD RBX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xDB, archivo_escritura); } // ADD RBX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xCB, archivo_escritura); } // ADD RBX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD3, archivo_escritura); } // ADD RBX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF3, archivo_escritura); } // ADD RBX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xFB, archivo_escritura); } // ADD RBX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xE3, archivo_escritura); } // ADD RBX, RSP
                }
                else if(strcmp(token_destino, "r_contador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC1, archivo_escritura); } // ADD RCX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD9, archivo_escritura); } // ADD RCX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC9, archivo_escritura); } // ADD RCX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD1, archivo_escritura); } // ADD RCX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF1, archivo_escritura); } // ADD RCX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF9, archivo_escritura); } // ADD RCX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xE1, archivo_escritura); } // ADD RCX, RSP
                }
                else if(strcmp(token_destino, "r_datos64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC2, archivo_escritura); } // ADD RDX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xDA, archivo_escritura); } // ADD RDX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xCA, archivo_escritura); } // ADD RDX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD2, archivo_escritura); } // ADD RDX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF2, archivo_escritura); } // ADD RDX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xFA, archivo_escritura); } // ADD RDX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xE2, archivo_escritura); } // ADD RDX, RSP
                }
                else if(strcmp(token_destino, "r_puntero64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC6, archivo_escritura); } // ADD RSI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xDE, archivo_escritura); } // ADD RSI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xCE, archivo_escritura); } // ADD RSI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD6, archivo_escritura); } // ADD RSI, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF6, archivo_escritura); } // ADD RSI, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xFE, archivo_escritura); } // ADD RSI, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xE6, archivo_escritura); } // ADD RSI, RSP
                }
                else if(strcmp(token_destino, "r_destino64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC7, archivo_escritura); } // ADD RDI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xDF, archivo_escritura); } // ADD RDI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xCF, archivo_escritura); } // ADD RDI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD7, archivo_escritura); } // ADD RDI, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF7, archivo_escritura); } // ADD RDI, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xFF, archivo_escritura); } // ADD RDI, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xE7, archivo_escritura); } // ADD RDI, RSP
                }
                else if(strcmp(token_destino, "r_pila64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xC4, archivo_escritura); } // ADD RSP, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xDC, archivo_escritura); } // ADD RSP, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xCC, archivo_escritura); } // ADD RSP, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xD4, archivo_escritura); } // ADD RSP, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xF4, archivo_escritura); } // ADD RSP, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xFC, archivo_escritura); } // ADD RSP, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x01, archivo_escritura); fputc(0xE4, archivo_escritura); } // ADD RSP, RSP
                }
            }
        }
        else if(strcmp(token, "o_exclusivo") == 0) {
            // --- ATAJO MATEMÁTICO (REGISTRO A REGISTRO) ---
            if (!isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                if (id_origen != -1 && id_destino != -1 && tam_origen == tam_destino) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08;
                    if (id_origen >= 8) rex |= 0x04;
                    if (id_destino >= 8) rex |= 0x01;

                    int opcode = (tam_destino == 8) ? 0x30 : 0x31;
                    int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);

                    if (tam_destino == 16) fputc(0x66, archivo_escritura); 
                    if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura); 
                    
                    fputc(opcode, archivo_escritura);
                    fputc(modrm, archivo_escritura);
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---

            if(isdigit(token_numero[0])) {
                // MODO INMEDIATO (Añadido)
                // 8 BITS (80 /6 ib)
                if(strcmp(token_registros, "r_acumulador8") == 0) { fputc(0x34, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador8") == 0) { fputc(0x80, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos8") == 0) { fputc(0x80, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base8") == 0) { fputc(0x80, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF7, archivo_escritura); }

                // 16 BITS (66 81 /6 iw)
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x35, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF7, archivo_escritura); }

                // 32 BITS (81 /6 id)
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0x35, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0x81, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0x81, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0x81, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0x81, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0x81, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0x81, archivo_escritura); fputc(0xF7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF7, archivo_escritura); }

                // 64 BITS (48 81 /6 id)
                else if(strcmp(token_registros, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x35, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF7, archivo_escritura); }
                else if(strcmp(token_registros, "r8_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF1, archivo_escritura); }
                else if(strcmp(token_registros, "r10_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF3, archivo_escritura); }
                else if(strcmp(token_registros, "r12_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF5, archivo_escritura); }
                else if(strcmp(token_registros, "r14_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_64") == 0) { fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF7, archivo_escritura); }

                // Escribir el inmediato
                int tam = obtener_tamano_registro(token_registros);
                int numero = atoi(token_numero);
                if (tam == 8) { fputc(numero, archivo_escritura); }
                else if (tam == 16) { short n = (short)numero; fwrite(&n, sizeof(short), 1, archivo_escritura); }
                else { fwrite(&numero, sizeof(int), 1, archivo_escritura); }
            }
        }
        

        else if(strcmp(token, "copiar") == 0) {
            

            // Verificar si token_numero es una etiqueta conocida
            int es_etiqueta = 0;
            for (int i = 0; i < num_etiquetas; i++) {
                if (strcmp(tabla_etiquetas[i].nombre, token_numero) == 0) {
                es_etiqueta = 1;
                break;
            }
        }
        if (es_etiqueta) {
            fprintf(stderr, "ERROR [Línea %d]: 'copiar' no puede cargar direcciones de etiquetas. Usa 'cargar_direccion %s, %s'\n", num_linea, token_numero, token_registros);
            num_errores++;
            continue;
        }

            // --- ATAJO MATEMÁTICO PARA REGISTROS NUEVOS (CON MEZCLA DE TAMAÑOS) ---
            if (!isdigit(token_numero[0])) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                if (id_origen != -1 && id_destino != -1 && tam_origen != 0 && tam_destino != 0) {
                    // Si los tamaños son iguales, MOV normal
                    if (tam_origen == tam_destino) {
                        int rex = 0x40;
                        if (tam_destino == 64) rex |= 0x08; // REX.W
                        if (id_origen >= 8) rex |= 0x04;
                        if (id_destino >= 8) rex |= 0x01;

                        int opcode = (tam_destino == 8) ? 0x88 : 0x89; // 0x88 para bytes
                        int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);

                        if (tam_destino == 16) fputc(0x66, archivo_escritura); // Prefijo 16 bits
                        if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura);
                        fputc(opcode, archivo_escritura);
                        fputc(modrm, archivo_escritura);
                    }
                    // Si el destino es MÁS GRANDE, usamos MOVZX (extensión con ceros)
                                        // Si el destino es MÁS GRANDE, usamos MOVZX (extensión con ceros)
                    else if (tam_destino > tam_origen) {
                        // Si el origen es de 32 bits, usamos MOV normal
                        if (tam_origen == 32) {
                            int opcode = 0x89;
                            int rex_mov = 0x40; // Sin REX.W porque el origen es 32 bits
                            if (id_origen >= 8) rex_mov |= 0x04; // REX.R para el origen (Reg)
                            if (id_destino >= 8) rex_mov |= 0x01; // REX.B para el destino (R/M)
                            
                            // Para MOV, Reg = Origen, R/M = Destino
                            int modrm_mov = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);

                            if (rex_mov != 0x40) fputc(rex_mov, archivo_escritura);
                            fputc(opcode, archivo_escritura);
                            fputc(modrm_mov, archivo_escritura);
                        } 
                        else {
                            // Para 8 y 16 bits usamos MOVZX
                            int rex = 0x40;
                            if (tam_destino == 64) rex |= 0x08; // REX.W
                            if (id_destino >= 8) rex |= 0x04; // REX.R para el destino (Reg)
                            if (id_origen >= 8) rex |= 0x01; // REX.B para el origen (R/M)
                            
                            // Para MOVZX, Reg = Destino, R/M = Origen
                            int modrm_movzx = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
                            int opcode2 = (tam_origen == 8) ? 0xB6 : 0xB7;

                            if (rex != 0x40) fputc(rex, archivo_escritura);
                            fputc(0x0F, archivo_escritura);
                            fputc(opcode2, archivo_escritura);
                            fputc(modrm_movzx, archivo_escritura);
                        }
                    }
                    // Si el destino es MÁS PEQUEÑO, el hardware trunca automáticamente (como 32->64)
                    else {
                        int rex = 0x40;
                        if (tam_destino == 64) rex |= 0x08;
                        if (id_origen >= 8) rex |= 0x04;
                        if (id_destino >= 8) rex |= 0x01;

                        int opcode = (tam_destino == 8) ? 0x88 : 0x89;
                        int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);

                        if (tam_destino == 16) fputc(0x66, archivo_escritura);
                        if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura);
                        fputc(opcode, archivo_escritura);
                        fputc(modrm, archivo_escritura);
                    }
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---

            if (isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) { 
                // MODO INMEDIATO
                
                // --- REGISTROS CLÁSICOS DE 8 BITS ---
                if(strcmp(token_registros, "r_acumulador8") == 0) { 
                    fputc(0xB0, archivo_escritura); 
                } // AL
                else if(strcmp(token_registros, "r_base8") == 0) { 
                    fputc(0xB3, archivo_escritura); 
                }      // BL
                else if(strcmp(token_registros, "r_contador8") == 0) { 
                    fputc(0xB1, archivo_escritura); 
                }  // CL
                else if(strcmp(token_registros, "r_datos8") == 0) { 
                    fputc(0xB2, archivo_escritura); 
                }     // DL
                else if(strcmp(token_registros, "r_pila8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0xB4, archivo_escritura); 
                }    // SPL
                else if(strcmp(token_registros, "r_puntero8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0xB6, archivo_escritura); 
                } // SIL
                else if(strcmp(token_registros, "r_destino8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0xB7, archivo_escritura); 
                } // DIL

                // --- REGISTROS ESPECIALES DE 8 BITS ---
                else if(strcmp(token_registros, "r8_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB5, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB7, archivo_escritura); 
                }

                // --- REGISTROS CLÁSICOS DE 16 BITS ---
                else if(strcmp(token_registros, "r_acumulador16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0xB8, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_base16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0xBB, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_contador16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0xB9, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_datos16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0xBA, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_pila16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0xBC, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_puntero16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0xBE, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_destino16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0xBF, archivo_escritura); 
                }
                
                // --- REGISTROS ESPECIALES DE 16 BITS ---
                else if(strcmp(token_registros, "r8_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xB8, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xB9, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xBA, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xBB, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xBC, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xBD, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xBE, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_16") == 0) { 
                    fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xBF, archivo_escritura); 
                }

                // Registros clasicos de 32 bits
                if(strcmp(token_registros, "r_acumulador32") == 0) {
                    fputc(0xB8, archivo_escritura) ; // MOV EAX
                } 
                else if(strcmp(token_registros, "r_base32") == 0) {
                    fputc(0xBB, archivo_escritura) ; // MOV EBX
                }
                else if(strcmp(token_registros, "r_contador32") == 0) {
                    fputc(0xB9, archivo_escritura) ; // MOV ECX, imm32
                }
                else if(strcmp(token_registros, "r_datos32") == 0) {
                    fputc(0xBA, archivo_escritura) ; // MOV EDX, imm32
                }
                else if(strcmp(token_registros, "r_puntero32") == 0) {
                    fputc(0xBE, archivo_escritura) ; // MOV ESI, imm32
                }
                else if(strcmp(token_registros, "r_destino32") == 0) {
                    fputc(0xBF, archivo_escritura) ; // MOV EDI, imm32
                }
                else if(strcmp(token_registros, "r_pila32") == 0) {
                    fputc(0xBC, archivo_escritura) ; // MOV ESP, imm32
                }
                // Registros especiales de 32 bits
                else if(strcmp(token_registros, "r8_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB8, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xB9, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xBA, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xBB, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xBC, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xBD, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xBE, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_32") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0xBF, archivo_escritura); 
                }
                // --- INICIO OPTIMIZACIÓN DE 64 BITS INMEDIATOS ---
                else if (strstr(token_registros, "64") != NULL) {
                    int id_reg = obtener_id_registro(token_registros);
                    long long valor = atoll(token_numero);

                    // Caso 1: Cabe en 32 bits sin signo (0 a 4.294.967.295) -> MOV r32, imm32
                    if (valor >= 0 && valor <= 4294967295LL) {
                        if (id_reg >= 8) fputc(0x41, archivo_escritura); // REX.B
                        fputc(0xB8 + (id_reg & 7), archivo_escritura);
                        int v32 = (int)valor;
                        fwrite(&v32, sizeof(int), 1, archivo_escritura);
                    }
                    // Caso 2: Cabe en 32 bits con signo -> MOV r64, imm32 (sign extended)
                    else if (valor >= -2147483648LL && valor <= 2147483647LL) {
                        fputc((id_reg >= 8) ? 0x49 : 0x48, archivo_escritura); // REX.W (+ REX.B)
                        fputc(0xC7, archivo_escritura);
                        fputc(0xC0 | (id_reg & 7), archivo_escritura); // ModR/M
                        int v32 = (int)valor;
                        fwrite(&v32, sizeof(int), 1, archivo_escritura);
                    }
                    // Caso 3: Valor gigante -> MOV r64, imm64 (10 bytes)
                    else {
                        fputc((id_reg >= 8) ? 0x49 : 0x48, archivo_escritura); // REX.W (+ REX.B)
                        fputc(0xB8 + (id_reg & 7), archivo_escritura);
                        fwrite(&valor, sizeof(long long), 1, archivo_escritura);
                    }
                    es_64 = 1;
                }
                // --- FIN OPTIMIZACIÓN DE 64 BITS INMEDIATOS --- 
                else if (strstr(token_registros, "32") != NULL) {
                    int numero = atoi(token_numero) ;
                    fwrite(&numero, sizeof(int), 1, archivo_escritura) ; // 4 bytes
                }
                else if (strstr(token_registros, "16") != NULL) {
                    short numero = (short)atoi(token_numero) ;
                    fwrite(&numero, sizeof(short), 1, archivo_escritura) ; // 2 bytes
                }
                else if (strstr(token_registros, "8") != NULL) {
                    char numero = (char)atoi(token_numero) ;
                    fputc(numero, archivo_escritura) ; // 1 byte
                }
            }
            else {
                // MODO REGISTRO A REGISTRO
                char *token_origen = token_numero;
                char *token_destino = token_registros;
                
                if(strcmp(token_destino, "r_acumulador64") == 0) {
                    if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xD8, archivo_escritura); } // MOV RAX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xC8, archivo_escritura); } // MOV RAX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xD0, archivo_escritura); } // MOV RAX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xF0, archivo_escritura); } // MOV RAX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xF8, archivo_escritura); } // MOV RAX, RDI
                }
                else if(strcmp(token_destino, "r_base64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xC3, archivo_escritura); } // MOV RBX, RAX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xCB, archivo_escritura); } // MOV RBX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xD3, archivo_escritura); } // MOV RBX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xF3, archivo_escritura); } // MOV RBX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xFB, archivo_escritura); } // MOV RBX, RDI
                }
                else if(strcmp(token_destino, "r_contador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xC1, archivo_escritura); } // MOV RCX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xD9, archivo_escritura); } // MOV RCX, RBX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xD1, archivo_escritura); } // MOV RCX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xF1, archivo_escritura); } // MOV RCX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xF9, archivo_escritura); } // MOV RCX, RDI
                }
                else if(strcmp(token_destino, "r_datos64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xC2, archivo_escritura); } // MOV RDX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xDA, archivo_escritura); } // MOV RDX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xCA, archivo_escritura); } // MOV RDX, RCX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xF2, archivo_escritura); } // MOV RDX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xFA, archivo_escritura); } // MOV RDX, RDI
                }
                else if(strcmp(token_destino, "r_puntero64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xC6, archivo_escritura); } // MOV RSI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xDE, archivo_escritura); } // MOV RSI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xCE, archivo_escritura); } // MOV RSI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xD6, archivo_escritura); } // MOV RSI, RDX
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xFE, archivo_escritura); } // MOV RSI, RDI
                }
                else if(strcmp(token_destino, "r_destino64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xC7, archivo_escritura); } // MOV RDI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xDF, archivo_escritura); } // MOV RDI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xCF, archivo_escritura); } // MOV RDI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xD7, archivo_escritura); } // MOV RDI, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xF7, archivo_escritura); } // MOV RDI, RSI
                }
                else if(strcmp(token_origen, "r_pila64") == 0) {
                    if(strcmp(token_destino, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xE0, archivo_escritura); } // MOV RAX, RSP
                    else if(strcmp(token_destino, "r_base64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xE3, archivo_escritura); } // MOV RBX, RSP
                    else if(strcmp(token_destino, "r_contador64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xE1, archivo_escritura); } // MOV RCX, RSP
                    else if(strcmp(token_destino, "r_datos64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xE2, archivo_escritura); } // MOV RDX, RSP
                    else if(strcmp(token_destino, "r_puntero64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xE6, archivo_escritura); } // MOV RSI, RSP
                    else if(strcmp(token_destino, "r_destino64") == 0) { fputc(0x48, archivo_escritura); fputc(0x89, archivo_escritura); fputc(0xE7, archivo_escritura); } // MOV RDI, RSP
                }
            } 
        } // <--- ESTA LLAVE CIERRA EL BLOQUE COPIAR

        
        else if(strcmp(token, "restar") == 0) {
            
            // --- ATAJO MATEMÁTICO PARA REGISTROS NUEVOS (RESTAR) ---
            if (!isdigit(token_numero[0])) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                if (id_origen != -1 && id_destino != -1 && tam_origen == tam_destino) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08; // REX.W
                    if (id_origen >= 8) rex |= 0x04; // REX.R
                    if (id_destino >= 8) rex |= 0x01; // REX.B

                    int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);
                    
                    // 0x28 para SUB de 8 bits, 0x29 para el resto
                    int opcode = (tam_destino == 8) ? 0x28 : 0x29; 

                    if (tam_destino == 16) fputc(0x66, archivo_escritura); 
                    if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura); 
                    
                    fputc(opcode, archivo_escritura);
                    fputc(modrm, archivo_escritura);
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---
            
            if(isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // --- REGISTROS CLÁSICOS DE 8 BITS ---
                if(strcmp(token_registros, "r_acumulador8") == 0) { fputc(0x2C, archivo_escritura); } // SUB AL, imm8
                else if(strcmp(token_registros, "r_base8") == 0) { fputc(0x80, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador8") == 0) { fputc(0x80, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos8") == 0) { fputc(0x80, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // --- REGISTROS ESPECIALES DE 8 BITS ---
                else if(strcmp(token_registros, "r8_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // --- REGISTROS CLÁSICOS DE 16 BITS ---
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x2D, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // --- REGISTROS ESPECIALES DE 16 BITS ---
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // --- REGISTROS CLÁSICOS DE 32 BITS ---
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0x2D, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0x81, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0x81, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0x81, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0x81, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0x81, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0x81, archivo_escritura); fputc(0xEF, archivo_escritura); }

                // --- REGISTROS ESPECIALES DE 32 BITS ---
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEF, archivo_escritura); }
                else if(strcmp(token_registros, "r_acumulador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x2D, archivo_escritura) ;
                    es_64 = 1 ;
                }
                else if(strcmp(token_registros, "r_base64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xEB, archivo_escritura) ;
                    es_64 = 1 ;
                }
                else if(strcmp(token_registros, "r_contador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xE9, archivo_escritura) ; // SUB RCX, imm32
                }
                else if(strcmp(token_registros, "r_datos64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xEA, archivo_escritura) ; // SUB RDX, imm32
                }
                else if(strcmp(token_registros, "r_puntero64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xEE, archivo_escritura) ; // SUB RSI, imm32
                }
                else if(strcmp(token_registros, "r_destino64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xEF, archivo_escritura) ; // SUB RDI, imm32
                }
                else if(strcmp(token_registros, "r_pila64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xEC, archivo_escritura) ; // SUB RSP, imm32
                }
                else if(strcmp(token_registros, "r8_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE8, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xE9, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEA, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEB, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEC, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xED, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEE, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xEF, archivo_escritura); 
                }
                int numero = atoi(token_numero) ;
                fwrite(&numero, sizeof(int), 1, archivo_escritura) ;
            }
            else {
                char *token_origen = token_numero;
                char *token_destino = token_registros;
                
                if(strcmp(token_destino, "r_acumulador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC0, archivo_escritura) ; } // SUB RAX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD8, archivo_escritura) ; } // SUB RAX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC8, archivo_escritura) ; } // SUB RAX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD0, archivo_escritura) ; } // SUB RAX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF0, archivo_escritura) ; } // SUB RAX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF8, archivo_escritura) ; } // SUB RAX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xE0, archivo_escritura) ; } // SUB RAX, RSP
                }
                else if(strcmp(token_destino, "r_base64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC3, archivo_escritura) ; } // SUB RBX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xDB, archivo_escritura) ; } // SUB RBX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xCB, archivo_escritura) ; } // SUB RBX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD3, archivo_escritura) ; } // SUB RBX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF3, archivo_escritura) ; } // SUB RBX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xFB, archivo_escritura) ; } // SUB RBX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xE3, archivo_escritura) ; } // SUB RBX, RSP
                }
                else if(strcmp(token_destino, "r_contador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC1, archivo_escritura) ; } // SUB RCX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD9, archivo_escritura) ; } // SUB RCX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC9, archivo_escritura) ; } // SUB RCX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD1, archivo_escritura) ; } // SUB RCX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF1, archivo_escritura) ; } // SUB RCX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF9, archivo_escritura) ; } // SUB RCX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xE1, archivo_escritura) ; } // SUB RCX, RSP
                }
                else if(strcmp(token_destino, "r_datos64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC2, archivo_escritura) ; } // SUB RDX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xDA, archivo_escritura) ; } // SUB RDX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xCA, archivo_escritura) ; } // SUB RDX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD2, archivo_escritura) ; } // SUB RDX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF2, archivo_escritura) ; } // SUB RDX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xFA, archivo_escritura) ; } // SUB RDX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xE2, archivo_escritura) ; } // SUB RDX, RSP
                }
                else if(strcmp(token_destino, "r_puntero64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC6, archivo_escritura) ; } // SUB RSI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xDE, archivo_escritura) ; } // SUB RSI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xCE, archivo_escritura) ; } // SUB RSI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD6, archivo_escritura) ; } // SUB RSI, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF6, archivo_escritura) ; } // SUB RSI, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xFE, archivo_escritura) ; } // SUB RSI, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xE6, archivo_escritura) ; } // SUB RSI, RSP
                }
                else if(strcmp(token_destino, "r_destino64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC7, archivo_escritura) ; } // SUB RDI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xDF, archivo_escritura) ; } // SUB RDI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xCF, archivo_escritura) ; } // SUB RDI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD7, archivo_escritura) ; } // SUB RDI, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF7, archivo_escritura) ; } // SUB RDI, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xFF, archivo_escritura) ; } // SUB RDI, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xE7, archivo_escritura) ; } // SUB RDI, RSP
                }
                else if(strcmp(token_destino, "r_pila64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xC4, archivo_escritura) ; } // SUB RSP, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xDC, archivo_escritura) ; } // SUB RSP, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xCC, archivo_escritura) ; } // SUB RSP, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xD4, archivo_escritura) ; } // SUB RSP, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xF4, archivo_escritura) ; } // SUB RSP, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xFC, archivo_escritura) ; } // SUB RSP, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x29, archivo_escritura) ; fputc(0xE4, archivo_escritura) ; } // SUB RSP, RSP
                }
            } 
        }
        
        else if(strcmp(token, "comparar") == 0) {
            
            // --- ATAJO MATEMÁTICO PARA REGISTROS NUEVOS (COMPARAR) ---
            if (!isdigit(token_numero[0])) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                if (id_origen != -1 && id_destino != -1 && tam_origen == tam_destino) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08; // REX.W
                    if (id_origen >= 8) rex |= 0x04; // REX.R
                    if (id_destino >= 8) rex |= 0x01; // REX.B

                    int modrm = 0xC0 | ((id_origen & 7) << 3) | (id_destino & 7);
                    
                    // 0x38 para CMP de 8 bits, 0x39 para el resto
                    int opcode = (tam_destino == 8) ? 0x38 : 0x39; 

                    if (tam_destino == 16) fputc(0x66, archivo_escritura); 
                    if (rex != 0x40 || tam_destino == 8) fputc(rex, archivo_escritura); 
                    
                    fputc(opcode, archivo_escritura);
                    fputc(modrm, archivo_escritura);
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---
            
            if(isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // MODO INMEDIATO
                // --- REGISTROS CLÁSICOS DE 8 BITS ---
                if(strcmp(token_registros, "r_acumulador8") == 0) { fputc(0x3C, archivo_escritura); } // CMP AL, imm8
                else if(strcmp(token_registros, "r_base8") == 0) { fputc(0x80, archivo_escritura); fputc(0xFB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador8") == 0) { fputc(0x80, archivo_escritura); fputc(0xF9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos8") == 0) { fputc(0x80, archivo_escritura); fputc(0xFA, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino8") == 0) { fputc(0x40, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFF, archivo_escritura); }
                // --- REGISTROS ESPECIALES DE 8 BITS ---
                else if(strcmp(token_registros, "r8_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xF9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFD, archivo_escritura); }
                else if(strcmp(token_registros, "r14_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_8") == 0) { fputc(0x41, archivo_escritura); fputc(0x80, archivo_escritura); fputc(0xFF, archivo_escritura); }

                // --- REGISTROS CLÁSICOS DE 16 BITS ---
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x3D, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFA, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFF, archivo_escritura); }
                // --- REGISTROS ESPECIALES DE 16 BITS ---
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFD, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFF, archivo_escritura); }

                // --- REGISTROS CLÁSICOS DE 32 BITS ---
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0x3D, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0x81, archivo_escritura); fputc(0xFB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0x81, archivo_escritura); fputc(0xF9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0x81, archivo_escritura); fputc(0xFA, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0x81, archivo_escritura); fputc(0xFC, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0x81, archivo_escritura); fputc(0xFE, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0x81, archivo_escritura); fputc(0xFF, archivo_escritura); }
                // --- REGISTROS ESPECIALES DE 32 BITS ---
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF8, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFA, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFC, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFD, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFE, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x41, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFF, archivo_escritura); }

                else if(strcmp(token_registros, "r_acumulador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x3D, archivo_escritura) ;
                    es_64 = 1 ;
                }
                else if(strcmp(token_registros, "r_base64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xFB, archivo_escritura) ;
                    es_64 = 1 ;
                }
                else if(strcmp(token_registros, "r_contador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xF9, archivo_escritura) ; // CMP RCX, imm32
                }
                else if(strcmp(token_registros, "r_datos64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xFA, archivo_escritura) ; // CMP RDX, imm32
                }
                else if(strcmp(token_registros, "r_puntero64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xFE, archivo_escritura) ; // CMP RSI, imm32
                }
                else if(strcmp(token_registros, "r_destino64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xFF, archivo_escritura) ; // CMP RDI, imm32
                }
                else if(strcmp(token_registros, "r_pila64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x81, archivo_escritura) ; fputc(0xFC, archivo_escritura) ; // CMP RSP, imm32
                }
                // --- NUEVOS REGISTROS r8_64 a r15_64 (INMEDIATO COMPARAR) ---
                else if(strcmp(token_registros, "r8_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF8, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xF9, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFA, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFB, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFC, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFD, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFE, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_64") == 0) { 
                    fputc(0x49, archivo_escritura); fputc(0x81, archivo_escritura); fputc(0xFF, archivo_escritura); 
                }
                if (strstr(token_registros, "16") != NULL) {
                    short numero = (short)atoi(token_numero);
                    fwrite(&numero, sizeof(short), 1, archivo_escritura); // 2 bytes
                } else if (strstr(token_registros, "8") != NULL) {
                    char numero = (char)atoi(token_numero);
                    fputc(numero, archivo_escritura); // 1 byte
                } else {
                    int numero = atoi(token_numero);
                    fwrite(&numero, sizeof(int), 1, archivo_escritura); // 4 bytes (32 y 64 bits)
                }
            }
            else {
                // MODO REGISTRO A REGISTRO
                char *token_origen = token_numero;
                char *token_destino = token_registros;
                
                if(strcmp(token_destino, "r_acumulador64") == 0) {
                    if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD8, archivo_escritura) ; } // CMP RAX, RBX
                    else if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC0, archivo_escritura) ; } // CMP RAX, RAX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC8, archivo_escritura) ; } // CMP RAX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD0, archivo_escritura) ; } // CMP RAX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF0, archivo_escritura) ; } // CMP RAX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF8, archivo_escritura) ; } // CMP RAX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xE0, archivo_escritura) ; } // CMP RAX, RSP
                }
                else if(strcmp(token_destino, "r_base64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC3, archivo_escritura) ; } // CMP RBX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xDB, archivo_escritura) ; } // CMP RBX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xCB, archivo_escritura) ; } // CMP RBX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD3, archivo_escritura) ; } // CMP RBX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF3, archivo_escritura) ; } // CMP RBX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xFB, archivo_escritura) ; } // CMP RBX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xE3, archivo_escritura) ; } // CMP RBX, RSP
                }
                else if(strcmp(token_destino, "r_contador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC1, archivo_escritura) ; } // CMP RCX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD9, archivo_escritura) ; } // CMP RCX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC9, archivo_escritura) ; } // CMP RCX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD1, archivo_escritura) ; } // CMP RCX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF1, archivo_escritura) ; } // CMP RCX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF9, archivo_escritura) ; } // CMP RCX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xE1, archivo_escritura) ; } // CMP RCX, RSP
                }
                else if(strcmp(token_destino, "r_datos64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC2, archivo_escritura) ; } // CMP RDX, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xDA, archivo_escritura) ; } // CMP RDX, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xCA, archivo_escritura) ; } // CMP RDX, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD2, archivo_escritura) ; } // CMP RDX, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF2, archivo_escritura) ; } // CMP RDX, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xFA, archivo_escritura) ; } // CMP RDX, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xE2, archivo_escritura) ; } // CMP RDX, RSP
                }
                else if(strcmp(token_destino, "r_puntero64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC6, archivo_escritura) ; } // CMP RSI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xDE, archivo_escritura) ; } // CMP RSI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xCE, archivo_escritura) ; } // CMP RSI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD6, archivo_escritura) ; } // CMP RSI, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF6, archivo_escritura) ; } // CMP RSI, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xFE, archivo_escritura) ; } // CMP RSI, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xE6, archivo_escritura) ; } // CMP RSI, RSP
                }
                else if(strcmp(token_destino, "r_destino64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC7, archivo_escritura) ; } // CMP RDI, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xDF, archivo_escritura) ; } // CMP RDI, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xCF, archivo_escritura) ; } // CMP RDI, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD7, archivo_escritura) ; } // CMP RDI, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF7, archivo_escritura) ; } // CMP RDI, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xFF, archivo_escritura) ; } // CMP RDI, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xE7, archivo_escritura) ; } // CMP RDI, RSP
                }
                else if(strcmp(token_destino, "r_pila64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xC4, archivo_escritura) ; } // CMP RSP, RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xDC, archivo_escritura) ; } // CMP RSP, RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xCC, archivo_escritura) ; } // CMP RSP, RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xD4, archivo_escritura) ; } // CMP RSP, RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xF4, archivo_escritura) ; } // CMP RSP, RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xFC, archivo_escritura) ; } // CMP RSP, RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x39, archivo_escritura) ; fputc(0xE4, archivo_escritura) ; } // CMP RSP, RSP
                }
            } 
        }
        else if(strcmp(token, "multiplicar") == 0) {
            
            // --- ATAJO MATEMÁTICO PARA REGISTROS NUEVOS (MULTIPLICAR) ---
            if (!isdigit(token_numero[0])) {
                int id_origen = obtener_id_registro(token_numero);
                int id_destino = obtener_id_registro(token_registros);
                int tam_origen = obtener_tamano_registro(token_numero);
                int tam_destino = obtener_tamano_registro(token_registros);

                // imul solo soporta 16, 32 y 64 bits en modo de 2 operandos
                if (id_origen != -1 && id_destino != -1 && tam_origen == tam_destino && tam_destino >= 16) {
                    int rex = 0x40;
                    if (tam_destino == 64) rex |= 0x08; // REX.W
                    if (id_destino >= 8) rex |= 0x04; // REX.R (para el destino en Reg)
                    if (id_origen >= 8) rex |= 0x01; // REX.B (para el origen en R/M)

                    // ¡ATENCIÓN AL ORDEN! Destino en el medio (Reg), Origen en la derecha (R/M)
                    int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
                    
                    // Prefijo para 16 bits
                    if (tam_destino == 16) fputc(0x66, archivo_escritura); 
                    
                    if (rex != 0x40) fputc(rex, archivo_escritura); 
                    
                    fputc(0x0F, archivo_escritura);
                    fputc(0xAF, archivo_escritura);
                    fputc(modrm, archivo_escritura);
                    continue;
                }
            }
            // --- FIN DEL ATAJO ---
            
            if(isdigit(token_numero[0]) || (token_numero[0] == '-' && isdigit(token_numero[1]))) {
                // MODO INMEDIATO (imul reg, reg, imm32)
                
                // --- REGISTROS CLÁSICOS DE 8 BITS (IMUL CORREGIDO) ---
                // (MOVZX EAX, registro; IMUL EAX, EAX, imm32; MOV registro, AL)
                if(strcmp(token_registros, "r_acumulador8") == 0) { 
                    // Para AL es más directo: IMUL EAX, EAX, imm32
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_base8") == 0) { 
                    fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC3, archivo_escritura); // MOVZX EAX, BL
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); // IMUL EAX, EAX, imm32
                    fputc(0x88, archivo_escritura); fputc(0xC3, archivo_escritura); // MOV BL, AL
                }
                else if(strcmp(token_registros, "r_contador8") == 0) { 
                    fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC1, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x88, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_datos8") == 0) { 
                    fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC2, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x88, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r_pila8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC4, archivo_escritura); // MOVZX EAX, SPL
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x40, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC4, archivo_escritura); // MOV SPL, AL
                }
                else if(strcmp(token_registros, "r_puntero8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC6, archivo_escritura); // MOVZX EAX, SIL
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x40, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC6, archivo_escritura); // MOV SIL, AL
                }
                else if(strcmp(token_registros, "r_destino8") == 0) { 
                    fputc(0x40, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC7, archivo_escritura); // MOVZX EAX, DIL
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x40, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC7, archivo_escritura); // MOV DIL, AL
                }

                // --- REGISTROS ESPECIALES DE 8 BITS (IMUL CORREGIDO) ---
                // (MOVZX EAX, r8b -> 41 0F B6 C0, etc)
                else if(strcmp(token_registros, "r8_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC1, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC1, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC2, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC3, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC3, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC4, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC5, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC5, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC6, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_8") == 0) { 
                    fputc(0x41, archivo_escritura); fputc(0x0F, archivo_escritura); fputc(0xB6, archivo_escritura); fputc(0xC7, archivo_escritura); 
                    fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                    fputc(0x41, archivo_escritura); fputc(0x88, archivo_escritura); fputc(0xC7, archivo_escritura); 
                }
                // --- REGISTROS CLÁSICOS DE 16 BITS (IMUL) ---
                else if(strcmp(token_registros, "r_acumulador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); }
                else if(strcmp(token_registros, "r_base16") == 0) { fputc(0x66, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xDB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador16") == 0) { fputc(0x66, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos16") == 0) { fputc(0x66, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xD2, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila16") == 0) { fputc(0x66, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero16") == 0) { fputc(0x66, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino16") == 0) { fputc(0x66, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xFF, archivo_escritura); }

                // --- REGISTROS ESPECIALES DE 16 BITS (IMUL) ---
                else if(strcmp(token_registros, "r8_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xD2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xDB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_16") == 0) { fputc(0x66, archivo_escritura); fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xFF, archivo_escritura); }

                // --- REGISTROS CLÁSICOS DE 32 BITS (IMUL) ---
                else if(strcmp(token_registros, "r_acumulador32") == 0) { fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); }
                else if(strcmp(token_registros, "r_base32") == 0) { fputc(0x69, archivo_escritura); fputc(0xDB, archivo_escritura); }
                else if(strcmp(token_registros, "r_contador32") == 0) { fputc(0x69, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r_datos32") == 0) { fputc(0x69, archivo_escritura); fputc(0xD2, archivo_escritura); }
                else if(strcmp(token_registros, "r_pila32") == 0) { fputc(0x69, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r_puntero32") == 0) { fputc(0x69, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r_destino32") == 0) { fputc(0x69, archivo_escritura); fputc(0xFF, archivo_escritura); }

                // --- REGISTROS ESPECIALES DE 32 BITS (IMUL) ---
                else if(strcmp(token_registros, "r8_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); }
                else if(strcmp(token_registros, "r9_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC9, archivo_escritura); }
                else if(strcmp(token_registros, "r10_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xD2, archivo_escritura); }
                else if(strcmp(token_registros, "r11_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xDB, archivo_escritura); }
                else if(strcmp(token_registros, "r12_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xE4, archivo_escritura); }
                else if(strcmp(token_registros, "r13_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xED, archivo_escritura); }
                else if(strcmp(token_registros, "r14_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xF6, archivo_escritura); }
                else if(strcmp(token_registros, "r15_32") == 0) { fputc(0x45, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xFF, archivo_escritura); }

                if(strcmp(token_registros, "r_acumulador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x69, archivo_escritura) ; fputc(0xC0, archivo_escritura) ; // IMUL RAX, RAX, imm32
                }
                else if(strcmp(token_registros, "r_base64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x69, archivo_escritura) ; fputc(0xDB, archivo_escritura) ; // IMUL RBX, RBX, imm32
                }
                else if(strcmp(token_registros, "r_contador64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x69, archivo_escritura) ; fputc(0xC9, archivo_escritura) ; // IMUL RCX, RCX, imm32
                }
                else if(strcmp(token_registros, "r_datos64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x69, archivo_escritura) ; fputc(0xD2, archivo_escritura) ; // IMUL RDX, RDX, imm32
                }
                else if(strcmp(token_registros, "r_puntero64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x69, archivo_escritura) ; fputc(0xF6, archivo_escritura) ; // IMUL RSI, RSI, imm32
                }
                else if(strcmp(token_registros, "r_destino64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x69, archivo_escritura) ; fputc(0xFF, archivo_escritura) ; // IMUL RDI, RDI, imm32
                }
                else if(strcmp(token_registros, "r_pila64") == 0) {
                    fputc(0x48, archivo_escritura) ; fputc(0x69, archivo_escritura) ; fputc(0xE4, archivo_escritura) ; // IMUL RSP, RSP, imm32
                }
                else if(strcmp(token_registros, "r_acumulador32") == 0) {
                    fputc(0x69, archivo_escritura) ; fputc(0xC0, archivo_escritura) ; // IMUL EAX, EAX, imm32
                }
                else if(strcmp(token_registros, "r_base32") == 0) {
                    fputc(0x69, archivo_escritura) ; fputc(0xDB, archivo_escritura) ; // IMUL EBX, EBX, imm32
                }
                // --- NUEVOS REGISTROS r8_64 a r15_64 (INMEDIATO MULTIPLICAR) ---
                else if(strcmp(token_registros, "r8_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC0, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r9_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xC9, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r10_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xD2, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r11_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xDB, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r12_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xE4, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r13_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xED, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r14_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xF6, archivo_escritura); 
                }
                else if(strcmp(token_registros, "r15_64") == 0) { 
                    fputc(0x4D, archivo_escritura); fputc(0x69, archivo_escritura); fputc(0xFF, archivo_escritura); 
                }
                // Escribir el inmediato con el tamaño correcto
                if (strstr(token_registros, "16") != NULL) {
                    short numero = (short)atoi(token_numero);
                    fwrite(&numero, sizeof(short), 1, archivo_escritura); // 2 bytes
                } else {
                    // Para 64, 32 y 8 bits usamos 4 bytes (imm32), 
                    // porque el de 8 bits lo hemos extendido a EAX
                    int numero = atoi(token_numero);
                    fwrite(&numero, sizeof(int), 1, archivo_escritura); // 4 bytes
                }
            }
            else {
                // MODO REGISTRO A REGISTRO (imul destino, origen)
                char *token_origen = token_numero;
                char *token_destino = token_registros;
                
                if(strcmp(token_destino, "r_acumulador64") == 0) {
                    if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC3, archivo_escritura) ; } // RAX * RBX
                    else if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC0, archivo_escritura) ; } // RAX * RAX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC1, archivo_escritura) ; } // RAX * RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC2, archivo_escritura) ; } // RAX * RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC6, archivo_escritura) ; } // RAX * RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC7, archivo_escritura) ; } // RAX * RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC4, archivo_escritura) ; } // RAX * RSP
                }
                else if(strcmp(token_destino, "r_base64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD8, archivo_escritura) ; } // RBX * RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xDB, archivo_escritura) ; } // RBX * RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD9, archivo_escritura) ; } // RBX * RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xDA, archivo_escritura) ; } // RBX * RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xDE, archivo_escritura) ; } // RBX * RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xDF, archivo_escritura) ; } // RBX * RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xDC, archivo_escritura) ; } // RBX * RSP
                }
                else if(strcmp(token_destino, "r_contador64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC8, archivo_escritura) ; } // RCX * RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xCB, archivo_escritura) ; } // RCX * RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xC9, archivo_escritura) ; } // RCX * RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xCA, archivo_escritura) ; } // RCX * RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xCE, archivo_escritura) ; } // RCX * RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xCF, archivo_escritura) ; } // RCX * RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xCC, archivo_escritura) ; } // RCX * RSP
                }
                else if(strcmp(token_destino, "r_datos64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD0, archivo_escritura) ; } // RDX * RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD3, archivo_escritura) ; } // RDX * RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD1, archivo_escritura) ; } // RDX * RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD2, archivo_escritura) ; } // RDX * RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD6, archivo_escritura) ; } // RDX * RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD7, archivo_escritura) ; } // RDX * RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xD4, archivo_escritura) ; } // RDX * RSP
                }
                else if(strcmp(token_destino, "r_puntero64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF0, archivo_escritura) ; } // RSI * RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF3, archivo_escritura) ; } // RSI * RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF1, archivo_escritura) ; } // RSI * RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF2, archivo_escritura) ; } // RSI * RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF6, archivo_escritura) ; } // RSI * RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF7, archivo_escritura) ; } // RSI * RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF4, archivo_escritura) ; } // RSI * RSP
                }
                else if(strcmp(token_destino, "r_destino64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF8, archivo_escritura) ; } // RDI * RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xFB, archivo_escritura) ; } // RDI * RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xF9, archivo_escritura) ; } // RDI * RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xFA, archivo_escritura) ; } // RDI * RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xFE, archivo_escritura) ; } // RDI * RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xFF, archivo_escritura) ; } // RDI * RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xFC, archivo_escritura) ; } // RDI * RSP
                }
                else if(strcmp(token_destino, "r_pila64") == 0) {
                    if(strcmp(token_origen, "r_acumulador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xE0, archivo_escritura) ; } // RSP * RAX
                    else if(strcmp(token_origen, "r_base64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xE3, archivo_escritura) ; } // RSP * RBX
                    else if(strcmp(token_origen, "r_contador64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xE1, archivo_escritura) ; } // RSP * RCX
                    else if(strcmp(token_origen, "r_datos64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xE2, archivo_escritura) ; } // RSP * RDX
                    else if(strcmp(token_origen, "r_puntero64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xE6, archivo_escritura) ; } // RSP * RSI
                    else if(strcmp(token_origen, "r_destino64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xE7, archivo_escritura) ; } // RSP * RDI
                    else if(strcmp(token_origen, "r_pila64") == 0) { fputc(0x48, archivo_escritura) ; fputc(0x0F, archivo_escritura) ; fputc(0xAF, archivo_escritura) ; fputc(0xE4, archivo_escritura) ; } // RSP * RSP
                }
            }
        }
        else if(strcmp(token, "dividir") == 0) {
            // Sintaxis: dividir <registro_divisor>
            // El dividendo siempre debe estar en r_acumulador64 (RAX)
            // (Ojo: para 8 bits el dividendo es AX, y para 16 bits es DX:AX. 
            // El XOR RDX, RDX limpia DX y EDX, así que funciona bien).
            
            // --- 64 BITS ---
            if(strcmp(token_numero, "r_acumulador64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura); // XOR RDX, RDX
                fputc(0x48, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV RAX
            }
            else if(strcmp(token_numero, "r_base64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x48, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV RBX
            }
            else if(strcmp(token_numero, "r_contador64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x48, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV RCX
            }
            else if(strcmp(token_numero, "r_datos64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x48, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV RDX
            }
            else if(strcmp(token_numero, "r_puntero64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x48, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV RSI
            }
            else if(strcmp(token_numero, "r_destino64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x48, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV RDI
            }
            else if(strcmp(token_numero, "r_pila64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x48, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV RSP
            }
            else if(strcmp(token_numero, "r8_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV R8
            }
            else if(strcmp(token_numero, "r9_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV R9
            }
            else if(strcmp(token_numero, "r10_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV R10
            }
            else if(strcmp(token_numero, "r11_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV R11
            }
            else if(strcmp(token_numero, "r12_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV R12
            }
            else if(strcmp(token_numero, "r13_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF5, archivo_escritura); // DIV R13
            }
            else if(strcmp(token_numero, "r14_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV R14
            }
            else if(strcmp(token_numero, "r15_64") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x49, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV R15
            }
            // --- 32 BITS ---
            else if(strcmp(token_numero, "r_acumulador32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0xF7, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV EAX
            }
            else if(strcmp(token_numero, "r_base32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0xF7, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV EBX
            }
            else if(strcmp(token_numero, "r_contador32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0xF7, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV ECX
            }
            else if(strcmp(token_numero, "r_datos32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0xF7, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV EDX
            }
            else if(strcmp(token_numero, "r_pila32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0xF7, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV ESP
            }
            else if(strcmp(token_numero, "r_puntero32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0xF7, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV ESI
            }
            else if(strcmp(token_numero, "r_destino32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0xF7, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV EDI
            }
            else if(strcmp(token_numero, "r8_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV R8D
            }
            else if(strcmp(token_numero, "r9_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV R9D
            }
            else if(strcmp(token_numero, "r10_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV R10D
            }
            else if(strcmp(token_numero, "r11_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV R11D
            }
            else if(strcmp(token_numero, "r12_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV R12D
            }
            else if(strcmp(token_numero, "r13_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF5, archivo_escritura); // DIV R13D
            }
            else if(strcmp(token_numero, "r14_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV R14D
            }
            else if(strcmp(token_numero, "r15_32") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV R15D
            }
            // --- 16 BITS ---
            else if(strcmp(token_numero, "r_acumulador16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV AX
            }
            else if(strcmp(token_numero, "r_base16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV BX
            }
            else if(strcmp(token_numero, "r_contador16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV CX
            }
            else if(strcmp(token_numero, "r_datos16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV DX
            }
            else if(strcmp(token_numero, "r_pila16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV SP
            }
            else if(strcmp(token_numero, "r_puntero16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV SI
            }
            else if(strcmp(token_numero, "r_destino16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV DI
            }
            else if(strcmp(token_numero, "r8_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV R8W
            }
            else if(strcmp(token_numero, "r9_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV R9W
            }
            else if(strcmp(token_numero, "r10_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV R10W
            }
            else if(strcmp(token_numero, "r11_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV R11W
            }
            else if(strcmp(token_numero, "r12_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV R12W
            }
            else if(strcmp(token_numero, "r13_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF5, archivo_escritura); // DIV R13W
            }
            else if(strcmp(token_numero, "r14_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV R14W
            }
            else if(strcmp(token_numero, "r15_16") == 0) {
                fputc(0x48, archivo_escritura); fputc(0x31, archivo_escritura); fputc(0xD2, archivo_escritura);
                fputc(0x66, archivo_escritura); fputc(0x41, archivo_escritura); fputc(0xF7, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV R15W
            }
            // --- 8 BITS ---
            else if(strcmp(token_numero, "r_acumulador8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0xF6, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV AL
            }
            else if(strcmp(token_numero, "r_base8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0xF6, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV BL
            }
            else if(strcmp(token_numero, "r_contador8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0xF6, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV CL
            }
            else if(strcmp(token_numero, "r_datos8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0xF6, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV DL
            }
            else if(strcmp(token_numero, "r_pila8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x40, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV SPL
            }
            else if(strcmp(token_numero, "r_puntero8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x40, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV SIL
            }
            else if(strcmp(token_numero, "r_destino8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x40, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV DIL
            }
            else if(strcmp(token_numero, "r8_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF0, archivo_escritura); // DIV R8B
            }
            else if(strcmp(token_numero, "r9_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF1, archivo_escritura); // DIV R9B
            }
            else if(strcmp(token_numero, "r10_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF2, archivo_escritura); // DIV R10B
            }
            else if(strcmp(token_numero, "r11_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF3, archivo_escritura); // DIV R11B
            }
            else if(strcmp(token_numero, "r12_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF4, archivo_escritura); // DIV R12B
            }
            else if(strcmp(token_numero, "r13_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF5, archivo_escritura); // DIV R13B
            }
            else if(strcmp(token_numero, "r14_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF6, archivo_escritura); // DIV R14B
            }
            else if(strcmp(token_numero, "r15_8") == 0) {
                fputc(0x30, archivo_escritura); fputc(0xE4, archivo_escritura); // XOR AH, AH
                fputc(0x41, archivo_escritura); fputc(0xF6, archivo_escritura); fputc(0xF7, archivo_escritura); // DIV R15B
            }
        }
// INSTRUCCIONES Y REGISTROS VECTORIALES (128 BITS)
else if(strcmp(token, "copiar_vector") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    
    if (id_destino != -1) {
        // ==========================================
        // CASO 1: Registro a Registro (xmm, xmm)
        // ==========================================
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04; // REX.R
            if (id_origen >= 8) rex |= 0x01;  // REX.B

            // ModR/M: reg = destino, r/m = origen
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);

            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura); // Escape SSE
            fputc(0x28, archivo_escritura); // Opcode MOVAPS (Reg a Reg)
            fputc(modrm, archivo_escritura);
            continue;
        }

        // ==========================================
        // CASO 2: Memoria a Registro ([mem], xmm)
        // ==========================================
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1; // Asumimos indirecto si es un registro sin corchetes
        }

        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }

            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                int rex = 0x40;
                if (id_destino >= 8) rex |= 0x04; // REX.R
                if (id_base >= 8) rex |= 0x01;    // REX.B

                int mod = 0;
                if (offset != 0) mod = 0x80;           // Desplazamiento de 32 bits
                else if ((id_base & 7) == 5) mod = 0x40; // RBP/R13 sin offset necesita disp8=0

                int rm = id_base & 7;
                int reg = id_destino & 7;

                if (rex != 0x40) fputc(rex, archivo_escritura);
                fputc(0x0F, archivo_escritura); 
                fputc(0x10, archivo_escritura); // Opcode MOVUPS (Memoria a Registro)
                
                if (rm == 4) { // RSP/R12 requiere byte SIB
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); // SIB: scale=0, index=4(none), base=4
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura); // disp8 = 0
                }
                continue;
            }
        }

        // ==========================================
        // CASO 3: Registro a Memoria (xmm, [mem])
        // ==========================================
        strcpy(nombre_memoria, token_registros); // ¡OJO: Aquí el destino es la memoria!
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1;
        }

        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }

            int id_base = obtener_id_registro(base_reg);
            // id_origen ya lo tenemos del principio de la función
            int id_origen_check = obtener_id_registro_vectorial(token_numero);
            
            if (id_base != -1 && id_origen_check != -1) {
                int rex = 0x40;
                if (id_origen_check >= 8) rex |= 0x04; // REX.R (ahora el reg es el origen)
                if (id_base >= 8) rex |= 0x01;         // REX.B

                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;

                int rm = id_base & 7;
                int reg = id_origen_check & 7; // ¡OJO: reg es el ORIGEN en este caso!

                if (rex != 0x40) fputc(rex, archivo_escritura);
                fputc(0x0F, archivo_escritura); 
                fputc(0x11, archivo_escritura); // Opcode MOVUPS (Registro a Memoria)
                
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura);
                }
                continue;
            }
        }
    }
}
    else if(strcmp(token, "cargar_vector") == 0) {
        // Sintaxis: cargar_vector [origen_memoria], xmm_destino
        int id_destino = obtener_id_registro_vectorial(token_registros);
        
        if (id_destino != -1) {
            char nombre_memoria[50];
            strcpy(nombre_memoria, token_numero);
            
            // Limpiar corchetes si existen
            if (nombre_memoria[0] == '[') {
                memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
                nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            }
            
            // Parsear base + offset
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }
            
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                int rex = 0x40;
                if (id_destino >= 8) rex |= 0x04; // REX.R
                if (id_base >= 8) rex |= 0x01;    // REX.B
                
                int mod = 0;
                if (offset != 0) mod = 0x80;           // disp32
                else if ((id_base & 7) == 5) mod = 0x40; // RBP/R13 necesita disp8=0
                
                int rm = id_base & 7;
                int reg = id_destino & 7;
                
                if (rex != 0x40) fputc(rex, archivo_escritura);
                fputc(0x0F, archivo_escritura); 
                fputc(0x10, archivo_escritura); // Opcode MOVUPS (mem → reg)
                
                if (rm == 4) { // RSP/R12 requiere SIB
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura);
                }
            }
        }
    }
    
    else if(strcmp(token, "mezclar_vector") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
    
        // El tercer token YA viene limpio gracias al parser principal
        int patron = atoi(token_tercero); 

        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04; // REX.R
            if (id_origen >= 8) rex |= 0x01;  // REX.B

            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);

            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura); // Escape SSE
            fputc(0xC6, archivo_escritura); // Opcode SHUFPS
            fputc(modrm, archivo_escritura);
            fputc(patron & 0xFF, archivo_escritura); // Byte inmediato
        }
    }

    else if(strcmp(token, "guardar_vector") == 0) {
        // Sintaxis: guardar_vector xmm_origen, [destino_memoria]
        int id_origen = obtener_id_registro_vectorial(token_numero);
        
        if (id_origen != -1) {
            char nombre_memoria[50];
            strcpy(nombre_memoria, token_registros);
            
            if (nombre_memoria[0] == '[') {
                memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
                nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            }
            
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }
            
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                int rex = 0x40;
                if (id_origen >= 8) rex |= 0x04; // REX.R
                if (id_base >= 8) rex |= 0x01;   // REX.B
                
                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;
                
                int rm = id_base & 7;
                int reg = id_origen & 7; // ¡OJO: aquí reg es el ORIGEN!
                
                if (rex != 0x40) fputc(rex, archivo_escritura);
                fputc(0x0F, archivo_escritura); 
                fputc(0x11, archivo_escritura); // Opcode MOVUPS (reg → mem)
                
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura);
                }
            }
        }
    }
else if(strcmp(token, "sumar_vector") == 0) {
    // token_numero = origen (puede ser xmm, [reg] o reg)
    // token_registros = destino (debe ser xmm)
    
    int id_destino = obtener_id_registro_vectorial(token_registros);
    
    if (id_destino != -1) {
        // ==========================================
        // CASO 1: Registro a Registro (xmm, xmm)
        // ==========================================
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04; // REX.R
            if (id_origen >= 8) rex |= 0x01;  // REX.B

            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);

            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura); // Escape SSE
            fputc(0x58, archivo_escritura); // Opcode ADDPS
            fputc(modrm, archivo_escritura);
            continue;
        }

        // ==========================================
        // CASO 2: Memoria a Registro ([reg] o reg, xmm)
        // ==========================================
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1; // Asumimos indirecto si es un registro sin corchetes
        }

        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }

            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                int rex = 0x40;
                if (id_destino >= 8) rex |= 0x04; // REX.R
                if (id_base >= 8) rex |= 0x01;    // REX.B

                int mod = 0;
                if (offset != 0) mod = 0x80;           // Desplazamiento de 32 bits
                else if ((id_base & 7) == 5) mod = 0x40; // RBP/R13 sin offset necesita disp8=0

                int rm = id_base & 7;
                int reg = id_destino & 7;

                // 1. Prefijo REX
                if (rex != 0x40) fputc(rex, archivo_escritura);
                
                // 2. Opcode ADDPS (0F 58)
                fputc(0x0F, archivo_escritura);
                fputc(0x58, archivo_escritura);
                
                // 3. ModR/M (y SIB si es necesario)
                if (rm == 4) { // RSP/R12 requiere byte SIB
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); // SIB: scale=0, index=4(none), base=4(RSP/R12)
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                // 4. Desplazamiento
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura); // disp8 = 0
                }
                continue;
            }
        }
    }
}
else if(strcmp(token, "restar_vector") == 0) {
    
    
    int id_destino = obtener_id_registro_vectorial(token_registros);
    
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04; // REX.R
            if (id_origen >= 8) rex |= 0x01;  // REX.B

            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);

            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura); 
            fputc(0x5C, archivo_escritura); 
            fputc(modrm, archivo_escritura);
            continue;
        }

        
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1; // Asumimos indirecto si es un registro sin corchetes
        }

        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }

            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                int rex = 0x40;
                if (id_destino >= 8) rex |= 0x04; // REX.R
                if (id_base >= 8) rex |= 0x01;    // REX.B

                int mod = 0;
                if (offset != 0) mod = 0x80;           
                else if ((id_base & 7) == 5) mod = 0x40; 

                int rm = id_base & 7;
                int reg = id_destino & 7;

                
                if (rex != 0x40) fputc(rex, archivo_escritura);
                
                // 2. Opcode ADDPS (0F 58)
                fputc(0x0F, archivo_escritura);
                fputc(0x5C, archivo_escritura);
                
                
                if (rm == 4) { 
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); 
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                // 4. Desplazamiento
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura); // disp8 = 0
                }
                continue;
            }
        }
    }
}
else if(strcmp(token, "multiplicar_vector") == 0) {
    
    
    int id_destino = obtener_id_registro_vectorial(token_registros);
    
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04; // REX.R
            if (id_origen >= 8) rex |= 0x01;  // REX.B

            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);

            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura); 
            fputc(0x59, archivo_escritura); 
            fputc(modrm, archivo_escritura);
            continue;
        }

        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1; // Asumimos indirecto si es un registro sin corchetes
        }

        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }

            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                int rex = 0x40;
                if (id_destino >= 8) rex |= 0x04; // REX.R
                if (id_base >= 8) rex |= 0x01;    // REX.B

                int mod = 0;
                if (offset != 0) mod = 0x80;           
                else if ((id_base & 7) == 5) mod = 0x40; 

                int rm = id_base & 7;
                int reg = id_destino & 7;

                
                if (rex != 0x40) fputc(rex, archivo_escritura);
                
                // 2. Opcode ADDPS (0F 58)
                fputc(0x0F, archivo_escritura);
                fputc(0x59, archivo_escritura);
                
                
                if (rm == 4) { 
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); 
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                // 4. Desplazamiento
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura); // disp8 = 0
                }
                continue;
            }
        }
    }
}
else if(strcmp(token, "dividir_vector") == 0) {
    
    
    int id_destino = obtener_id_registro_vectorial(token_registros);
    
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04; // REX.R
            if (id_origen >= 8) rex |= 0x01;  // REX.B

            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);

            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura); 
            fputc(0x5E, archivo_escritura); 
            fputc(modrm, archivo_escritura);
            continue;
        }

        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1; // Asumimos indirecto si es un registro sin corchetes
        }

        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            
            if (mas != NULL) {
                *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
            } else if (menos != NULL) {
                *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
            } else {
                strcpy(base_reg, nombre_memoria);
            }

            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                int rex = 0x40;
                if (id_destino >= 8) rex |= 0x04; // REX.R
                if (id_base >= 8) rex |= 0x01;    // REX.B

                int mod = 0;
                if (offset != 0) mod = 0x80;           
                else if ((id_base & 7) == 5) mod = 0x40; 

                int rm = id_base & 7;
                int reg = id_destino & 7;

                
                if (rex != 0x40) fputc(rex, archivo_escritura);
                
                // 2. Opcode ADDPS (0F 58)
                fputc(0x0F, archivo_escritura);
                fputc(0x5E, archivo_escritura);
                
                
                if (rm == 4) { 
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura); 
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                
                // 4. Desplazamiento
                if (mod == 0x80) {
                    fwrite(&offset, sizeof(int), 1, archivo_escritura);
                } else if (mod == 0x40) {
                    fputc(0x00, archivo_escritura); // disp8 = 0
                }
                continue;
            }
        }
    }
}
    else if(strcmp(token, "y_vector") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04;
            if (id_origen >= 8) rex |= 0x01;
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura);
            fputc(0x54, archivo_escritura); // Opcode ANDPS
            fputc(modrm, archivo_escritura);
        }
    }
    else if(strcmp(token, "o_vector") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04;
            if (id_origen >= 8) rex |= 0x01;
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura);
            fputc(0x56, archivo_escritura); // Opcode ORPS
            fputc(modrm, archivo_escritura);
        }
    }
    else if(strcmp(token, "o_exclusivo_vector") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04;
            if (id_origen >= 8) rex |= 0x01;
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura);
            fputc(0x57, archivo_escritura); // Opcode XORPS
            fputc(modrm, archivo_escritura);
        }
    }
    else if(strcmp(token, "comparar_vectigu") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04;
            if (id_origen >= 8) rex |= 0x01;
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura);
            fputc(0xC2, archivo_escritura); // Opcode CMPPS
            fputc(modrm, archivo_escritura);
            fputc(0x00, archivo_escritura); // Inmediato: Igual (EQ)
        }
    }
    else if(strcmp(token, "comparar_vectmen") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04;
            if (id_origen >= 8) rex |= 0x01;
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura);
            fputc(0xC2, archivo_escritura); // Opcode CMPPS
            fputc(modrm, archivo_escritura);
            fputc(0x01, archivo_escritura); // Inmediato: Menor que (LT)
        }
    }
    else if(strcmp(token, "comparar_vectormenigu") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04;
            if (id_origen >= 8) rex |= 0x01;
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura);
            fputc(0xC2, archivo_escritura); // Opcode CMPPS
            fputc(modrm, archivo_escritura);
            fputc(0x02, archivo_escritura); // Inmediato: Menor o igual (LE)
        }
    }
    else if(strcmp(token, "comparar_vectordist") == 0) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        int id_destino = obtener_id_registro_vectorial(token_registros);
        if (id_origen != -1 && id_destino != -1) {
            int rex = 0x40;
            if (id_destino >= 8) rex |= 0x04;
            if (id_origen >= 8) rex |= 0x01;
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            if (rex != 0x40) fputc(rex, archivo_escritura);
            fputc(0x0F, archivo_escritura);
            fputc(0xC2, archivo_escritura); // Opcode CMPPS
            fputc(modrm, archivo_escritura);
            fputc(0x04, archivo_escritura); // Inmediato: Distinto (NEQ)
        }
    }
    
// INSTRUCCIONES Y REGISTROS VECTORIALES (256 BITS)
else if(strcmp(token, "vrestar_vector") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            fputc(0xC4, archivo_escritura);
            int byte2 = 0xE1;
            if (id_destino >= 8) byte2 &= ~0x80;
            if (id_origen >= 8) byte2 &= ~0x20; // ✅ CORREGIDO: bit ~B
            fputc(byte2, archivo_escritura);
            
            int vvvv = (~id_destino) & 0xF;
            int byte3 = (0x7C & 0x87) | (vvvv << 3); // ✅ CORREGIDO: 0x7D (pp=01)
            fputc(byte3, archivo_escritura);
            
            fputc(0x5C, archivo_escritura); // Opcode VSUBPS
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            fputc(modrm, archivo_escritura);
            continue;
        }
        
        // Soporte para operando de memoria (mismo bloque que vsumar_vector, pero con 0x5C)
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1;
        }
        
        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            if (mas != NULL) { *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1); } 
            else if (menos != NULL) { *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1); } 
            else { strcpy(base_reg, nombre_memoria); }
            
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                fputc(0xC4, archivo_escritura);
                int byte2 = 0xE1;
                if (id_destino >= 8) byte2 &= ~0x80;
                if (id_base >= 8) byte2 &= ~0x20; // ✅ CORREGIDO: bit ~B
                fputc(byte2, archivo_escritura);
                
                int vvvv = (~id_destino) & 0xF;
                int byte3 = (0x7C & 0x87) | (vvvv << 3);
                fputc(byte3, archivo_escritura);
                
                fputc(0x5C, archivo_escritura); // Opcode VSUBPS
                
                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;
                int rm = id_base & 7;
                int reg = id_destino & 7;
                
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
                continue;
            }
        }
    }
}
else if(strcmp(token, "vsumar_vector") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            fputc(0xC4, archivo_escritura);
            int byte2 = 0xE1;
            if (id_destino >= 8) byte2 &= ~0x80;
            if (id_origen >= 8) byte2 &= ~0x20; // ✅ CORREGIDO: bit ~B
            fputc(byte2, archivo_escritura);
            
            int vvvv = (~id_destino) & 0xF;
            int byte3 = (0x7C & 0x87) | (vvvv << 3); // ✅ CORREGIDO: 0x7D (pp=01)
            fputc(byte3, archivo_escritura);
            
            fputc(0x58, archivo_escritura); // Opcode VADDPS
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            fputc(modrm, archivo_escritura);
            continue;
        }
        
        // Soporte para operando de memoria
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1;
        }
        
        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            if (mas != NULL) { *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1); } 
            else if (menos != NULL) { *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1); } 
            else { strcpy(base_reg, nombre_memoria); }
            
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                fputc(0xC4, archivo_escritura);
                int byte2 = 0xE1;
                if (id_destino >= 8) byte2 &= ~0x80;
                if (id_base >= 8) byte2 &= ~0x20; // ✅ CORREGIDO: bit ~B
                fputc(byte2, archivo_escritura);
                
                int vvvv = (~id_destino) & 0xF;
                int byte3 = (0x7C & 0x87) | (vvvv << 3);
                fputc(byte3, archivo_escritura);
                
                fputc(0x58, archivo_escritura); // Opcode VADDPS
                
                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;
                int rm = id_base & 7;
                int reg = id_destino & 7;
                
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
                continue;
            }
        }
    }
}
else if(strcmp(token, "vsqrt_vector") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            fputc(0xC4, archivo_escritura);
            int byte2 = 0xE1;
            if (id_destino >= 8) byte2 &= ~0x80;
            if (id_origen >= 8) byte2 &= ~0x20;
            fputc(byte2, archivo_escritura);
            
            // VSQRTPS: vvvv = ~origen (fuente), reg = destino
            int vvvv = (~id_origen) & 0xF;
            int byte3 = (0x7C & 0x87) | (vvvv << 3);
            fputc(byte3, archivo_escritura);
            
            fputc(0x51, archivo_escritura); // Opcode VSQRTPS
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            fputc(modrm, archivo_escritura);
            continue;
        }
        
        // Soporte para operando de memoria: vsqrt_vector ymm_destino, [r_base]
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1;
        }
        
        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            if (mas != NULL) { *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1); } 
            else if (menos != NULL) { *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1); } 
            else { strcpy(base_reg, nombre_memoria); }
            
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                fputc(0xC4, archivo_escritura);
                int byte2 = 0xE1;
                if (id_destino >= 8) byte2 &= ~0x80;
                if (id_base >= 8) byte2 &= ~0x20;
                fputc(byte2, archivo_escritura);
                
                // VSQRTPS memoria: vvvv = ~destino (no usado, pero se pone a 1111)
                int vvvv = 0xF;
                int byte3 = (0x7C & 0x87) | (vvvv << 3);
                fputc(byte3, archivo_escritura);
                
                fputc(0x51, archivo_escritura); // Opcode VSQRTPS
                
                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;
                int rm = id_base & 7;
                int reg = id_destino & 7;
                
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
                continue;
            }
        }
    }
}
else if(strcmp(token, "vcargar_vector") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    
    if (id_destino != -1) {
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
        }
        
        char base_reg[50] = "";
        long offset = 0;
        char *mas = strchr(nombre_memoria, '+');
        char *menos = strchr(nombre_memoria, '-');
        
        if (mas != NULL) {
            *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
        } else if (menos != NULL) {
            *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
        } else {
            strcpy(base_reg, nombre_memoria);
        }
        
        int id_base = obtener_id_registro(base_reg);
        if (id_base != -1) {
            // Byte 1: VEX 3 bytes
            fputc(0xC4, archivo_escritura);
            
            // Byte 2: R invertido, X=0, B invertido, mapa 0F
            int byte2 = 0xE1;
            if (id_destino >= 8) byte2 &= ~0x80;
            if (id_base >= 8) byte2 &= ~0x20;
            fputc(byte2, archivo_escritura);
            
            // Byte 3: W=0, vvvv=1111, L=1 (256 bits), pp=00 (VMOVUPS)
            fputc(0x7C, archivo_escritura);
            
            // Opcode: VMOVUPS (10)
            fputc(0x10, archivo_escritura);
            
            // ModR/M
            int mod = 0;
            if (offset != 0) mod = 0x80;
            else if ((id_base & 7) == 5) mod = 0x40;
            
            int rm = id_base & 7;
            int reg = id_destino & 7;
            
            if (rm == 4) {
                fputc(mod | (reg << 3) | 4, archivo_escritura);
                fputc(0x24, archivo_escritura);
            } else {
                fputc(mod | (reg << 3) | rm, archivo_escritura);
            }
            
            if (mod == 0x80) {
                fwrite(&offset, sizeof(int), 1, archivo_escritura);
            } else if (mod == 0x40) {
                fputc(0x00, archivo_escritura);
            }
        }
    }
}
else if(strcmp(token, "vguardar_vector") == 0) {
    int id_origen = obtener_id_registro_vectorial(token_numero);
    
    if (id_origen != -1) {
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_registros);
        
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
        }
        
        char base_reg[50] = "";
        long offset = 0;
        char *mas = strchr(nombre_memoria, '+');
        char *menos = strchr(nombre_memoria, '-');
        
        if (mas != NULL) {
            *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
        } else if (menos != NULL) {
            *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
        } else {
            strcpy(base_reg, nombre_memoria);
        }
        
        int id_base = obtener_id_registro(base_reg);
        if (id_base != -1) {
            fputc(0xC4, archivo_escritura);
            
            int byte2 = 0xE1;
            if (id_origen >= 8) byte2 &= ~0x80;
            if (id_base >= 8) byte2 &= ~0x20;
            fputc(byte2, archivo_escritura);
            
            fputc(0x7C, archivo_escritura);
            
            // Opcode: VMOVUPS (11)
            fputc(0x11, archivo_escritura);
            
            int mod = 0;
            if (offset != 0) mod = 0x80;
            else if ((id_base & 7) == 5) mod = 0x40;
            
            int rm = id_base & 7;
            int reg = id_origen & 7;
            
            if (rm == 4) {
                fputc(mod | (reg << 3) | 4, archivo_escritura);
                fputc(0x24, archivo_escritura);
            } else {
                fputc(mod | (reg << 3) | rm, archivo_escritura);
            }
            
            if (mod == 0x80) {
                fwrite(&offset, sizeof(int), 1, archivo_escritura);
            } else if (mod == 0x40) {
                fputc(0x00, archivo_escritura);
            }
        }
    }
}
else if(strcmp(token, "convert_flotent") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            fputc(0xC4, archivo_escritura);
            int byte2 = 0xE1;
            if (id_destino >= 8) byte2 &= ~0x80;
            if (id_origen >= 8) byte2 &= ~0x20;
            fputc(byte2, archivo_escritura);
            
            // CVTTPS2DQ: vvvv = ~origen (fuente), reg = destino
            int vvvv = (~id_origen) & 0xF;
            // ⚠️ CVTTPS2DQ requiere pp=01 (0x7D), NO 0x7C
            int byte3 = (0x7E & 0x87) | (vvvv << 3);
            fputc(byte3, archivo_escritura);
            
            fputc(0x5B, archivo_escritura); // Opcode CVTTPS2DQ
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            fputc(modrm, archivo_escritura);
            continue;
        }
        
        // Soporte para operando de memoria (excepción temporal)
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1;
        }
        
        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            if (mas != NULL) { *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1); } 
            else if (menos != NULL) { *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1); } 
            else { strcpy(base_reg, nombre_memoria); }
            
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                fputc(0xC4, archivo_escritura);
                int byte2 = 0xE1;
                if (id_destino >= 8) byte2 &= ~0x80;
                if (id_base >= 8) byte2 &= ~0x20;
                fputc(byte2, archivo_escritura);
                
                // CVTTPS2DQ memoria: vvvv = ~destino (no usado, pero se pone a 1111)
                int vvvv = 0xF;
                // ⚠️ CVTTPS2DQ requiere pp=01 (0x7D)
                int byte3 = (0x7E & 0x87) | (vvvv << 3);
                fputc(byte3, archivo_escritura);
                
                fputc(0x5B, archivo_escritura); // Opcode CVTTPS2DQ
                
                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;
                int rm = id_base & 7;
                int reg = id_destino & 7;
                
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
                continue;
            }
        }
    }
}
else if(strcmp(token, "vmin_vector") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            fputc(0xC4, archivo_escritura);
            int byte2 = 0xE1;
            if (id_destino >= 8) byte2 &= ~0x80;
            if (id_origen >= 8) byte2 &= ~0x20;
            fputc(byte2, archivo_escritura);
            int vvvv = (~id_destino) & 0xF;
            int byte3 = (0x7C & 0x87) | (vvvv << 3);
            fputc(byte3, archivo_escritura);
            fputc(0x5D, archivo_escritura); // Opcode VMINPS
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            fputc(modrm, archivo_escritura);
            continue;
        }
        // Soporte para operando de memoria
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1;
        }
        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            if (mas != NULL) { *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1); }
            else if (menos != NULL) { *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1); }
            else { strcpy(base_reg, nombre_memoria); }
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                fputc(0xC4, archivo_escritura);
                int byte2 = 0xE1;
                if (id_destino >= 8) byte2 &= ~0x80;
                if (id_base >= 8) byte2 &= ~0x20;
                fputc(byte2, archivo_escritura);
                int vvvv = (~id_destino) & 0xF;
                int byte3 = (0x7C & 0x87) | (vvvv << 3);
                fputc(byte3, archivo_escritura);
                fputc(0x5D, archivo_escritura); // Opcode VMINPS
                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;
                int rm = id_base & 7;
                int reg = id_destino & 7;
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
                continue;
            }
        }
    }
}
else if(strcmp(token, "vmax_vector") == 0) {
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_destino != -1) {
        int id_origen = obtener_id_registro_vectorial(token_numero);
        if (id_origen != -1) {
            fputc(0xC4, archivo_escritura);
            int byte2 = 0xE1;
            if (id_destino >= 8) byte2 &= ~0x80;
            if (id_origen >= 8) byte2 &= ~0x20;
            fputc(byte2, archivo_escritura);
            int vvvv = (~id_destino) & 0xF;
            int byte3 = (0x7C & 0x87) | (vvvv << 3);
            fputc(byte3, archivo_escritura);
            fputc(0x5F, archivo_escritura); // Opcode VMAXPS
            int modrm = 0xC0 | ((id_destino & 7) << 3) | (id_origen & 7);
            fputc(modrm, archivo_escritura);
            continue;
        }
        // Soporte para operando de memoria
        char nombre_memoria[50];
        strcpy(nombre_memoria, token_numero);
        int es_indirecto = 0;
        if (nombre_memoria[0] == '[') {
            memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
            nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
            es_indirecto = 1;
        } else if (strncmp(nombre_memoria, "r_", 2) == 0) {
            es_indirecto = 1;
        }
        if (es_indirecto) {
            char base_reg[50] = "";
            long offset = 0;
            char *mas = strchr(nombre_memoria, '+');
            char *menos = strchr(nombre_memoria, '-');
            if (mas != NULL) { *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1); }
            else if (menos != NULL) { *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1); }
            else { strcpy(base_reg, nombre_memoria); }
            int id_base = obtener_id_registro(base_reg);
            if (id_base != -1) {
                fputc(0xC4, archivo_escritura);
                int byte2 = 0xE1;
                if (id_destino >= 8) byte2 &= ~0x80;
                if (id_base >= 8) byte2 &= ~0x20;
                fputc(byte2, archivo_escritura);
                int vvvv = (~id_destino) & 0xF;
                int byte3 = (0x7C & 0x87) | (vvvv << 3);
                fputc(byte3, archivo_escritura);
                fputc(0x5F, archivo_escritura); // Opcode VMAXPS
                int mod = 0;
                if (offset != 0) mod = 0x80;
                else if ((id_base & 7) == 5) mod = 0x40;
                int rm = id_base & 7;
                int reg = id_destino & 7;
                if (rm == 4) {
                    fputc(mod | (reg << 3) | 4, archivo_escritura);
                    fputc(0x24, archivo_escritura);
                } else {
                    fputc(mod | (reg << 3) | rm, archivo_escritura);
                }
                if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
                else if (mod == 0x40) fputc(0x00, archivo_escritura);
                continue;
            }
        }
    }
}
else if (strcmp(token, "vmultiplicar_vector") == 0) {
    int id_origen = obtener_id_registro_vectorial(token_numero);
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_origen != -1 && id_destino != -1) {
        fputc(0xC4, archivo_escritura);
        int byte2 = 0xE1;
        if (id_destino >= 8) byte2 &= ~0x80; // ~R
        if (id_origen >= 8) byte2 &= ~0x20;  
        fputc(byte2, archivo_escritura);
        
        int vvvv = (~id_destino) & 0xF;
        int byte3 = (0x7C & 0x87) | (vvvv << 3); 
        fputc(byte3, archivo_escritura);
        
        fputc(0x59, archivo_escritura); // Opcode VMULPS
        int modrm = 0xC0 | ((id_destino & 0x7) << 3) | (id_origen & 0x7);
        fputc(modrm, archivo_escritura);
    }
    continue;
}
else if (strcmp(token, "vdividir_vector") == 0) {
    int id_origen = obtener_id_registro_vectorial(token_numero);
    int id_destino = obtener_id_registro_vectorial(token_registros);
    if (id_origen != -1 && id_destino != -1) {
        fputc(0xC4, archivo_escritura);
        int byte2 = 0xE1;
        if (id_destino >= 8) byte2 &= ~0x80; // ~R
        if (id_origen >= 8) byte2 &= ~0x20;  // ✅ CORREGIDO: bit ~B
        fputc(byte2, archivo_escritura);
        
        int vvvv = (~id_destino) & 0xF;
        int byte3 = (0x7C & 0x87) | (vvvv << 3); 
        fputc(byte3, archivo_escritura);
        
        fputc(0x5E, archivo_escritura); // Opcode VDIVPS
        int modrm = 0xC0 | ((id_destino & 0x7) << 3) | (id_origen & 0x7);
        fputc(modrm, archivo_escritura);
    }
    continue;
}
else if(strcmp(token, "mezclar_vect256") == 0) {
    int id_origen = obtener_id_registro_vectorial(token_numero);
    int id_destino = obtener_id_registro_vectorial(token_registros);
    int patron = atoi(token_tercero);
    
    if (id_origen != -1 && id_destino != -1) {
        fputc(0xC4, archivo_escritura);
        
        int byte2 = 0xE1;
        if (id_destino >= 8) byte2 &= ~0x80;
        if (id_origen >= 8) byte2 &= ~0x40;
        fputc(byte2, archivo_escritura);
        
        // ✅ FIX: vvvv = destino invertido (no origen)
        int vvvv = (~id_origen) & 0xF;
        int byte3 = (0x7C & 0x87) | (vvvv << 3);
        fputc(byte3, archivo_escritura);
        
        fputc(0xC6, archivo_escritura);
        
        int modrm = 0xC0 | ((id_destino & 0x7) << 3) | (id_origen & 0x7);
        fputc(modrm, archivo_escritura);
        
        fputc(patron & 0xFF, archivo_escritura);
    }
    continue;
}
else if (strcmp(token, "vfma_vector") == 0) {
    // Limpiar posibles saltos de línea residuales en el tercer token
    if (token_tercero != NULL) {
        token_tercero[strcspn(token_tercero, "\r\n")] = 0;
    }

    int id_a = obtener_id_registro_vectorial(token_numero);
    int id_b = obtener_id_registro_vectorial(token_registros);
    int id_c = obtener_id_registro_vectorial(token_tercero);
    
    if (id_a != -1 && id_b != -1 && id_c != -1) {
        // Byte 1: VEX de 3 bytes
        fputc(0xC4, archivo_escritura);
        
        // Byte 2: ~R, ~X, ~B, m=00010 (mapa 0F 38)
        int byte2 = 0xE2; 
        if (id_c >= 8) byte2 &= ~0x80;      
        if (id_a >= 8) byte2 &= ~0x20;      
        fputc(byte2, archivo_escritura);
        
        // Byte 3: W=0, vvvv=~id_b, L=1 (256 bits), pp=01 (66h)
        int byte3 = 0x05 | ((~id_b & 0xF) << 3);
        fputc(byte3, archivo_escritura);
        
        // Opcode: 98 (vfmadd213ps)
        fputc(0xB8, archivo_escritura);
        
        // ModR/M: mod=11, reg=id_c (destino), rm=id_a (fuente2)
        int modrm = 0xC0 | ((id_c & 7) << 3) | (id_a & 7);
        fputc(modrm, archivo_escritura);
    }
    continue;
}
else if (strcmp(token, "replicar_escalar") == 0) {
    // vbroadcastss ymm_dest, [mem] → C4 E2 7D 18 /r
    // Sintaxis: replicar_escalar [r_puntero], ymm_destino
    // token_numero = "[r_puntero64]", token_registros = "ymm1_256"

    int id_destino = obtener_id_registro_vectorial(token_registros);

    // Parsing de memoria IGUAL que vcargar_vector
    char nombre_memoria[50];
    strcpy(nombre_memoria, token_numero);
    if (nombre_memoria[0] == '[') {
        memmove(nombre_memoria, nombre_memoria + 1, strlen(nombre_memoria));
        nombre_memoria[strlen(nombre_memoria) - 1] = '\0';
    }

    char base_reg[50] = "";
    long offset = 0;
    char *mas = strchr(nombre_memoria, '+');
    char *menos = strchr(nombre_memoria, '-');
    if (mas != NULL) {
        *mas = '\0'; strcpy(base_reg, nombre_memoria); offset = atoi(mas + 1);
    } else if (menos != NULL) {
        *menos = '\0'; strcpy(base_reg, nombre_memoria); offset = -atoi(menos + 1);
    } else {
        strcpy(base_reg, nombre_memoria);
    }

    // MISMA función que usa vcargar_vector (no tabla inventada)
    int id_base = obtener_id_registro(base_reg);

    // DEBUG: aquí sí están declaradas las variables
    

    if (id_destino != -1 && id_base != -1) {
        fputc(0xC4, archivo_escritura);

        // Byte 2: mapa 0F38 (vbroadcastss)
        int byte2 = 0xE2;
        if (id_destino >= 8) byte2 &= ~0x80;
        if (id_base >= 8) byte2 &= ~0x40;
        fputc(byte2, archivo_escritura);

        // Byte 3: W=0, vvvv=1111, L=1, pp=01 (66h)
        fputc(0x7D, archivo_escritura);

        // Opcode: 18 (VBROADCASTSS)
        fputc(0x18, archivo_escritura);

        // ModR/M con los mismos casos especiales de vcargar_vector
        int mod = 0;
        if (offset != 0) mod = 0x80;
        else if ((id_base & 7) == 5) mod = 0x40;

        int rm = id_base & 7;
        int reg = id_destino & 7;

        if (rm == 4) {
            fputc(mod | (reg << 3) | 4, archivo_escritura);
            fputc(0x24, archivo_escritura);
        } else {
            fputc(mod | (reg << 3) | rm, archivo_escritura);
        }

        if (mod == 0x80) fwrite(&offset, sizeof(int), 1, archivo_escritura);
        else if (mod == 0x40) fputc(0x00, archivo_escritura);
    }
    continue;
}
    if (!es_valido && token != NULL) {
    fprintf(stderr, "ERROR [Línea %d]: Instrucción o directiva desconocida '%s'\n", num_linea, token);
    num_errores++;
}
} // <--- CIERRA EL WHILE


    if (num_errores > 0) {
    fprintf(stderr, "\nCompilación fallida: %d error(es) encontrado(s).\n", num_errores);
    return;
}
    // Calcular los tamaños reales
long posicion_final = ftell(archivo_escritura);

if (offset_codigo == -1) offset_codigo = TAMANO_CABECERA; 

long tamano_codigo = 0;
long tamano_datos = 0;
long tamano_constantes = 0;

// ORDEN REAL EN TU ARCHIVO: .datos -> .constantes -> .codigo
if (offset_datos != -1) {
    if (offset_constantes != -1) {
        tamano_datos = offset_constantes - offset_datos;
    } else if (offset_codigo != -1) {
        tamano_datos = offset_codigo - offset_datos;
    } else {
        tamano_datos = posicion_final - offset_datos;
    }
}

if (offset_constantes != -1) {
    if (offset_codigo != -1) {
        tamano_constantes = offset_codigo - offset_constantes;
    } else {
        tamano_constantes = posicion_final - offset_constantes;
    }
}

if (offset_codigo != -1) {
    tamano_codigo = posicion_final - offset_codigo;
}

// ✅ FIX: Forzar tamano_reservado a ser múltiplo de página y mínimo 4096
// Si hay algo reservado, asegurar que tenga al menos una página
if (tamano_reservado > 0) {
    tamano_reservado = ((tamano_reservado + 4095) & ~4095); // Alinear a página
} else {
    tamano_reservado = 0;
}

// Guardar tabla de relocalizaciones
long offset_reloc = ftell(archivo_escritura);
long tamano_reloc = num_relocaciones * sizeof(Relocacion);
if (num_relocaciones > 0) {
    fwrite(tabla_reloc, sizeof(Relocacion), num_relocaciones, archivo_escritura);
}

// Escribir cabecera JMA v3
fseek(archivo_escritura, 0, SEEK_SET);

CabeceraJMA cabecera_final;
memset(&cabecera_final, 0, sizeof(CabeceraJMA));

memcpy(cabecera_final.firma, "JMA", 3);
cabecera_final.version = 3;
cabecera_final.entry_point = 0x400000;
cabecera_final.offset_codigo = offset_codigo;
cabecera_final.tamano_codigo = tamano_codigo;
cabecera_final.offset_datos = offset_datos;
cabecera_final.tamano_datos = tamano_datos;
cabecera_final.offset_constantes = offset_constantes;
cabecera_final.tamano_constantes = tamano_constantes;
cabecera_final.tamano_reservado = tamano_reservado; // ✅ Ahora alineado a página
cabecera_final.tamano_heap_inicial = 1048576;
cabecera_final.offset_relocalizaciones = offset_reloc;
cabecera_final.tamano_relocalizaciones = tamano_reloc;

fwrite(&cabecera_final, sizeof(CabeceraJMA), 1, archivo_escritura);

if (num_errores > 0) {
    fprintf(stderr, "\nCompilación fallida: %d error(es) encontrado(s).\n", num_errores);
    return;
}


} // <--- CIERRA LA FUNCIÓN


void cargar_y_ejecutar(const char *nombre_archivo) {
    FILE *archivo = fopen(nombre_archivo, "rb");
    if (archivo == NULL) { printf("Error: No se pudo abrir %s\n", nombre_archivo); return; }

    CabeceraJMA cabecera;
    fread(&cabecera, sizeof(CabeceraJMA), 1, archivo);

    if (memcmp(cabecera.firma, "JMA", 3) != 0) {
        printf("Error: El archivo no es un ejecutable JMA valido.\n"); fclose(archivo); return;
    }
    if (cabecera.version != 3) {
        printf("Error: Formato de archivo antiguo (JMA v%d).\n", cabecera.version); fclose(archivo); return;
    }

    fseek(archivo, 0, SEEK_END);
    long tamano_archivo = ftell(archivo);
    fseek(archivo, 0, SEEK_SET);
    int fd = fileno(archivo);

    // Leer el archivo a un buffer temporal para copiar secciones
    char *buffer = malloc(tamano_archivo);
    fread(buffer, 1, tamano_archivo, archivo);
    fclose(archivo);

    // Alineación a página
    #define ALN(x) (((x) + 4095) & ~4095)

    // Calcular offsets de cada sección dentro de la arena (contiguos, alineados)
    long off_codigo = 0;
    long off_datos  = off_codigo + ALN(cabecera.tamano_codigo);
    long off_const  = off_datos  + ALN(cabecera.tamano_datos);
    long off_bss    = off_const  + ALN(cabecera.tamano_constantes);
    long off_heap   = off_bss    + ALN(cabecera.tamano_reservado);
    long arena_size = off_heap   + ALN(cabecera.tamano_heap_inicial);
    if (arena_size < 4096) arena_size = 4096;

    // 1. Reservar la arena (sin permisos aún)
    void *arena = mmap(NULL, arena_size, PROT_NONE,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (arena == MAP_FAILED) { printf("Error al reservar arena\n"); free(buffer); return; }

    // 2. Mapear cada sección dentro de la arena con MAP_FIXED y sus permisos
    void *codigo_inicio = NULL, *datos_inicio = NULL, *constantes_inicio = NULL;
    void *reservado_inicio = NULL, *heap_inicio = NULL;

    if (cabecera.tamano_codigo > 0) {
        codigo_inicio = mmap((char*)arena + off_codigo, ALN(cabecera.tamano_codigo),
                             PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
        memcpy(codigo_inicio, buffer + cabecera.offset_codigo, cabecera.tamano_codigo);
    }
    if (cabecera.tamano_datos > 0) {
        datos_inicio = mmap((char*)arena + off_datos, ALN(cabecera.tamano_datos),
                            PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
        memcpy(datos_inicio, buffer + cabecera.offset_datos, cabecera.tamano_datos);
    }
    if (cabecera.tamano_constantes > 0) {
        constantes_inicio = mmap((char*)arena + off_const, ALN(cabecera.tamano_constantes),
                                 PROT_READ | PROT_WRITE,   // RW temporal para copiar
                                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
        memcpy(constantes_inicio, buffer + cabecera.offset_constantes, cabecera.tamano_constantes);
        mprotect(constantes_inicio, ALN(cabecera.tamano_constantes), PROT_READ); // luego RO
    }
    if (cabecera.tamano_reservado > 0) {
        reservado_inicio = mmap((char*)arena + off_bss, ALN(cabecera.tamano_reservado),
                                PROT_READ | PROT_WRITE,
                                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    }
    if (cabecera.tamano_heap_inicial > 0) {
        heap_inicio = mmap((char*)arena + off_heap, ALN(cabecera.tamano_heap_inicial),
                           PROT_READ | PROT_WRITE,
                           MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    }

    free(buffer);

    // 3. Opción B: puntero del heap al FINAL de .datos
    if (heap_inicio && datos_inicio && cabecera.tamano_datos >= 8) {
        void *final_datos = (char*)datos_inicio + cabecera.tamano_datos - 8;
        *((void**)final_datos) = heap_inicio;
    }

    // 4. Procesar relocalizaciones (codigo aún es RW)
    if (cabecera.tamano_relocalizaciones > 0 && codigo_inicio != NULL) {
        Relocacion *relocs = (Relocacion*)malloc(cabecera.tamano_relocalizaciones);
        FILE *a2 = fopen(nombre_archivo, "rb");
        fseek(a2, cabecera.offset_relocalizaciones, SEEK_SET);
        fread(relocs, 1, cabecera.tamano_relocalizaciones, a2);
        fclose(a2);
        int num_relocs = cabecera.tamano_relocalizaciones / sizeof(Relocacion);

        for (int i = 0; i < num_relocs; i++) {
            void *base_destino = NULL;
            switch (relocs[i].tipo_seccion) {
                case 0: base_destino = datos_inicio;      break; // .datos
                case 1: base_destino = constantes_inicio; break; // .constantes
                case 2: base_destino = reservado_inicio;  break; // .reservado
            }
            if (!base_destino) continue;
            void *destino = (char*)base_destino + relocs[i].offset_en_seccion;
            void *rip = (char*)codigo_inicio + relocs[i].offset_en_codigo + 4;
            *(int*)((char*)codigo_inicio + relocs[i].offset_en_codigo) = (int)((char*)destino - (char*)rip);
        }
        free(relocs);
    }

    // 5. W^X: bloquear codigo a RX ahora que ya parcheamos
    if (codigo_inicio != NULL)
        mprotect(codigo_inicio, ALN(cabecera.tamano_codigo), PROT_READ | PROT_EXEC);

    void *punto_entrada = (char*)codigo_inicio + (cabecera.entry_point - 0x400000);

    asm volatile (
        "andq $-16, %%rsp\n"
        "jmp *%0\n"
        : : "r" (punto_entrada) : "memory"
    );
}