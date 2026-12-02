Referencia Técnica: Ensamblador Modular Español

1. Mapa de Registros
Para mantener la sintaxis en español, el ensamblador mapea los siguientes nombres a los registros nativos de la arquitectura x86_64:

### Registros Vectoriales de 128 bits (SSE)

| Nombre en ENSMES | Registro x86_64 | ID | Tipo |
| :--- | :--- | :--- | :--- |
| `xmm0_128` | XMM0 | 0 | Vectorial SSE |
| `xmm1_128` | XMM1 | 1 | Vectorial SSE |
| `xmm2_128` | XMM2 | 2 | Vectorial SSE |
| `xmm3_128` | XMM3 | 3 | Vectorial SSE |
| `xmm4_128` | XMM4 | 4 | Vectorial SSE |
| `xmm5_128` | XMM5 | 5 | Vectorial SSE |
| `xmm6_128` | XMM6 | 6 | Vectorial SSE |
| `xmm7_128` | XMM7 | 7 | Vectorial SSE |
| `xmm8_128` | XMM8 | 8 | Vectorial SSE |
| `xmm9_128` | XMM9 | 9 | Vectorial SSE |
| `xmm10_128` | XMM10 | 10 | Vectorial SSE |
| `xmm11_128` | XMM11 | 11 | Vectorial SSE |
| `xmm12_128` | XMM12 | 12 | Vectorial SSE |
| `xmm13_128` | XMM13 | 13 | Vectorial SSE |
| `xmm14_128` | XMM14 | 14 | Vectorial SSE |
| `xmm15_128` | XMM15 | 15 | Vectorial SSE |

**Capacidad:** Cada registro XMM almacena **4 floats de 32 bits** (128 bits totales) empaquetados, permitiendo operaciones SIMD (Single Instruction, Multiple Data).

**Nota importante:** Los registros vectoriales operan en un banco de registros independiente de los registros de propósito general (GPR). No se pueden mezclar en operaciones aritméticas (ej. `sumar_vector xmm0_128, r_acumulador64` es ilegal).

---


### Registros de 64 bits (QWORD)
| Nombre en ENSMES | Registro x86_64 | ID | Tipo |
| :--- | :--- | :--- | :--- |
| `r_acumulador64` | RAX | 0 | Clásico |
| `r_contador64` | RCX | 1 | Clásico |
| `r_datos64` | RDX | 2 | Clásico |
| `r_base64` | RBX | 3 | Clásico |
| `r_pila64` | RSP | 4 | Clásico |
| `r_puntero64` | RSI | 6 | Clásico |
| `r_destino64` | RDI | 7 | Clásico |
| `r8_64` - `r15_64` | R8 - R15 | 8 - 15 | Especiales |

### Registros de 32 bits (DWORD)
| Nombre en ENSMES | Registro x86_64 | ID | Tipo |
| :--- | :--- | :--- | :--- |
| `r_acumulador32` | EAX | 0 | Clásico |
| `r_contador32` | ECX | 1 | Clásico |
| `r_datos32` | EDX | 2 | Clásico |
| `r_base32` | EBX | 3 | Clásico |
| `r_pila32` | ESP | 4 | Clásico |
| `r_puntero32` | ESI | 6 | Clásico |
| `r_destino32` | EDI | 7 | Clásico |
| `r8_32` - `r15_32` | R8D - R15D | 8 - 15 | Especiales |

### Registros de 16 bits (WORD)
| Nombre en ENSMES | Registro x86_64 | ID | Tipo |
| :--- | :--- | :--- | :--- |
| `r_acumulador16` | AX | 0 | Clásico |
| `r_contador16` | CX | 1 | Clásico |
| `r_datos16` | DX | 2 | Clásico |
| `r_base16` | BX | 3 | Clásico |
| `r_pila16` | SP | 4 | Clásico |
| `r_puntero16` | SI | 6 | Clásico |
| `r_destino16` | DI | 7 | Clásico |
| `r8_16` - `r15_16` | R8W - R15W | 8 - 15 | Especiales |

### Registros de 8 bits (BYTE)
| Nombre en ENSMES | Registro x86_64 | ID | Tipo |
| :--- | :--- | :--- | :--- |
| `r_acumulador8` | AL | 0 | Clásico |
| `r_contador8` | CL | 1 | Clásico |
| `r_datos8` | DL | 2 | Clásico |
| `r_base8` | BL | 3 | Clásico |
| `r_pila8` | SPL | 4 | Clásico (Requiere REX) |
| `r_puntero8` | SIL | 6 | Clásico (Requiere REX) |
| `r_destino8` | DIL | 7 | Clásico (Requiere REX) |
| `r8_8` - `r15_8` | R8B - R15B | 8 - 15 | Especiales |

(Nota: copiar permite mover datos entre registros de distinto tamaño)


2. Conjunto de Instrucciones:

1. pausa

Operandos: Ninguno.

Opcode: 0x90

Descripción: No Operation (NOP). No hace nada, útil para temporización o parches.

2. volver

Operandos: Ninguno.

Opcode: 0xC3

Descripción: Return (RET). Devuelve el control a la dirección de retorno.

3. terminar

Operandos: Ninguno.

Opcode: 0xB8 0x3C 0x00 0x00 0x00 (RAX=60) + 0xBF 0x00 0x00 0x00 0x00 (RDI=0) + 0x0F 0x05 (syscall)

Descripción: Realiza una llamada al sistema (sys_exit) para finalizar el programa de forma limpia.

4. copiar (MOV)

Operandos: 
- Inmediato a Registro: copiar <numero>, <registro_destino> (ej. copiar 12345, r_acumulador64)
- Registro a Registro: copiar <registro_origen>, <registro_destino> (ej. copiar r_base64, r_acumulador64)

**Registros soportados:** Todos los registros base (`r_acumulador64`... `r_pila64`) y los especiales (`r8_64`... `r15_64`).
**Registros soportados:** Todos los registros base y los especiales de 64, 32, 16 y 8 bits.

Descripción: Mueve (copia) un valor inmediato o el contenido de un registro origen a un registro destino. No afecta a los flags de la CPU.

--- MODO INMEDIATO (Inmediato a Registro) ---
Escribe un valor numérico directamente en el registro.

Registros de 32 bits (4 bytes):
  0xB8 + imm32 -> MOV EAX, imm32 (Destino: r_acumulador32)
  0xBB + imm32 -> MOV EBX, imm32 (Destino: r_base32)

Registros de 64 bits (8 bytes):
  0x48 0xB8 + imm64 -> MOV RAX, imm64 (Destino: r_acumulador64)
  0x48 0xBB + imm64 -> MOV RBX, imm64 (Destino: r_base64)
  0x48 0xB9 + imm64 -> MOV RCX, imm64 (Destino: r_contador64)
  0x48 0xBA + imm64 -> MOV RDX, imm64 (Destino: r_datos64)
  0x48 0xBE + imm64 -> MOV RSI, imm64 (Destino: r_puntero64)
  0x48 0xBF + imm64 -> MOV RDI, imm64 (Destino: r_destino64)

--- MODO REGISTRO A REGISTRO (64 bits) ---
Copia el valor de un registro a otro. Usa el opcode base 0x48 0x89 (MOV).

Destino: r_acumulador64 (RAX)
  0x48 0x89 0xD8 -> MOV RAX, RBX (origen: r_base64)
  0x48 0x89 0xC8 -> MOV RAX, RCX (origen: r_contador64)
  0x48 0x89 0xD0 -> MOV RAX, RDX (origen: r_datos64)
  0x48 0x89 0xF0 -> MOV RAX, RSI (origen: r_puntero64)
  0x48 0x89 0xF8 -> MOV RAX, RDI (origen: r_destino64)

Destino: r_base64 (RBX)
  0x48 0x89 0xC3 -> MOV RBX, RAX (origen: r_acumulador64)
  0x48 0x89 0xCB -> MOV RBX, RCX (origen: r_contador64)
  0x48 0x89 0xD3 -> MOV RBX, RDX (origen: r_datos64)
  0x48 0x89 0xF3 -> MOV RBX, RSI (origen: r_puntero64)
  0x48 0x89 0xFB -> MOV RBX, RDI (origen: r_destino64)

Destino: r_contador64 (RCX)
  0x48 0x89 0xC1 -> MOV RCX, RAX (origen: r_acumulador64)
  0x48 0x89 0xD9 -> MOV RCX, RBX (origen: r_base64)
  0x48 0x89 0xD1 -> MOV RCX, RDX (origen: r_datos64)
  0x48 0x89 0xF1 -> MOV RCX, RSI (origen: r_puntero64)
  0x48 0x89 0xF9 -> MOV RCX, RDI (origen: r_destino64)

Destino: r_datos64 (RDX)
  0x48 0x89 0xC2 -> MOV RDX, RAX (origen: r_acumulador64)
  0x48 0x89 0xDA -> MOV RDX, RBX (origen: r_base64)
  0x48 0x89 0xCA -> MOV RDX, RCX (origen: r_contador64)
  0x48 0x89 0xF2 -> MOV RDX, RSI (origen: r_puntero64)
  0x48 0x89 0xFA -> MOV RDX, RDI (origen: r_destino64)

Destino: r_puntero64 (RSI)
  0x48 0x89 0xC6 -> MOV RSI, RAX (origen: r_acumulador64)
  0x48 0x89 0xDE -> MOV RSI, RBX (origen: r_base64)
  0x48 0x89 0xCE -> MOV RSI, RCX (origen: r_contador64)
  0x48 0x89 0xD6 -> MOV RSI, RDX (origen: r_datos64)
  0x48 0x89 0xFE -> MOV RSI, RDI (origen: r_destino64)

Destino: r_destino64 (RDI)
  0x48 0x89 0xC7 -> MOV RDI, RAX (origen: r_acumulador64)
  0x48 0x89 0xDF -> MOV RDI, RBX (origen: r_base64)
  0x48 0x89 0xCF -> MOV RDI, RCX (origen: r_contador64)
  0x48 0x89 0xD7 -> MOV RDI, RDX (origen: r_datos64)
  0x48 0x89 0xF7 -> MOV RDI, RSI (origen: r_puntero64)

--- ORIGEN ESPECIAL: r_pila64 (RSP) ---
Copia el valor del puntero de pila (RSP) a otro registro.
  0x48 0x89 0xE0 -> MOV RAX, RSP (Destino: r_acumulador64)
  0x48 0x89 0xE3 -> MOV RBX, RSP (Destino: r_base64)
  0x48 0x89 0xE1 -> MOV RCX, RSP (Destino: r_contador64)
  0x48 0x89 0xE2 -> MOV RDX, RSP (Destino: r_datos64)
  0x48 0x89 0xE6 -> MOV RSI, RSP (Destino: r_puntero64)
  0x48 0x89 0xE7 -> MOV RDI, RSP (Destino: r_destino64)


5. sumar (ADD)

Operandos: 
- Inmediato a Registro: sumar <numero>, <registro_destino> (ej. sumar 10, r_acumulador64)
- Registro a Registro: sumar <registro_origen>, <registro_destino> (ej. sumar r_base64, r_acumulador64)

**Registros soportados:** Todos los registros base (`r_acumulador64`... `r_pila64`) y los especiales (`r8_64`... `r15_64`).
**Registros soportados:** Todos los registros y todos los tamaños.

*(Nota técnica: Para los registros r8-r15, el ensamblador utiliza un atajo matemático basado en el prefijo REX y la máscara `& 7` para generar el ModR/M correcto sin necesidad de if/else redundantes).*

Descripción: Suma el valor inmediato o el contenido del registro origen al registro destino, guardando el resultado en el destino. Afecta a los flags de la CPU.

--- MODO INMEDIATO (Inmediato a Registro) ---
Suma un valor numérico (32 bits) directamente al registro.

Registros de 32 bits:
  0x05 + imm32 -> ADD EAX, imm32 (Destino: r_acumulador32)
  0x81 0xC3 + imm32 -> ADD EBX, imm32 (Destino: r_base32)

Registros de 64 bits:
  0x48 0x05 + imm32 -> ADD RAX, imm32 (Destino: r_acumulador64)
  0x48 0x81 0xC3 + imm32 -> ADD RBX, imm32 (Destino: r_base64)
  0x48 0x81 0xC1 + imm32 -> ADD RCX, imm32 (Destino: r_contador64)
  0x48 0x81 0xC2 + imm32 -> ADD RDX, imm32 (Destino: r_datos64)
  0x48 0x81 0xC6 + imm32 -> ADD RSI, imm32 (Destino: r_puntero64)
  0x48 0x81 0xC7 + imm32 -> ADD RDI, imm32 (Destino: r_destino64)
  0x48 0x81 0xC4 + imm32 -> ADD RSP, imm32 (Destino: r_pila64)

--- MODO REGISTRO A REGISTRO (64 bits) ---
Suma el contenido del registro origen al registro destino. Opcode base 0x48 0x01.

Destino: r_acumulador64 (RAX)
  0x48 0x01 0xD8 -> ADD RAX, RBX (origen: r_base64)
  0x48 0x01 0xC0 -> ADD RAX, RAX (origen: r_acumulador64)
  0x48 0x01 0xC8 -> ADD RAX, RCX (origen: r_contador64)
  0x48 0x01 0xD0 -> ADD RAX, RDX (origen: r_datos64)
  0x48 0x01 0xF0 -> ADD RAX, RSI (origen: r_puntero64)
  0x48 0x01 0xF8 -> ADD RAX, RDI (origen: r_destino64)
  0x48 0x01 0xE0 -> ADD RAX, RSP (origen: r_pila64)

Destino: r_base64 (RBX)
  0x48 0x01 0xC3 -> ADD RBX, RAX (origen: r_acumulador64)
  0x48 0x01 0xDB -> ADD RBX, RBX (origen: r_base64)
  0x48 0x01 0xCB -> ADD RBX, RCX (origen: r_contador64)
  0x48 0x01 0xD3 -> ADD RBX, RDX (origen: r_datos64)
  0x48 0x01 0xF3 -> ADD RBX, RSI (origen: r_puntero64)
  0x48 0x01 0xFB -> ADD RBX, RDI (origen: r_destino64)
  0x48 0x01 0xE3 -> ADD RBX, RSP (origen: r_pila64)

Destino: r_contador64 (RCX)
  0x48 0x01 0xC1 -> ADD RCX, RAX (origen: r_acumulador64)
  0x48 0x01 0xD9 -> ADD RCX, RBX (origen: r_base64)
  0x48 0x01 0xC9 -> ADD RCX, RCX (origen: r_contador64)
  0x48 0x01 0xD1 -> ADD RCX, RDX (origen: r_datos64)
  0x48 0x01 0xF1 -> ADD RCX, RSI (origen: r_puntero64)
  0x48 0x01 0xF9 -> ADD RCX, RDI (origen: r_destino64)
  0x48 0x01 0xE1 -> ADD RCX, RSP (origen: r_pila64)

Destino: r_datos64 (RDX)
  0x48 0x01 0xC2 -> ADD RDX, RAX (origen: r_acumulador64)
  0x48 0x01 0xDA -> ADD RDX, RBX (origen: r_base64)
  0x48 0x01 0xCA -> ADD RDX, RCX (origen: r_contador64)
  0x48 0x01 0xD2 -> ADD RDX, RDX (origen: r_datos64)
  0x48 0x01 0xF2 -> ADD RDX, RSI (origen: r_puntero64)
  0x48 0x01 0xFA -> ADD RDX, RDI (origen: r_destino64)
  0x48 0x01 0xE2 -> ADD RDX, RSP (origen: r_pila64)

Destino: r_puntero64 (RSI)
  0x48 0x01 0xC6 -> ADD RSI, RAX (origen: r_acumulador64)
  0x48 0x01 0xDE -> ADD RSI, RBX (origen: r_base64)
  0x48 0x01 0xCE -> ADD RSI, RCX (origen: r_contador64)
  0x48 0x01 0xD6 -> ADD RSI, RDX (origen: r_datos64)
  0x48 0x01 0xF6 -> ADD RSI, RSI (origen: r_puntero64)
  0x48 0x01 0xFE -> ADD RSI, RDI (origen: r_destino64)
  0x48 0x01 0xE6 -> ADD RSI, RSP (origen: r_pila64)

Destino: r_destino64 (RDI)
  0x48 0x01 0xC7 -> ADD RDI, RAX (origen: r_acumulador64)
  0x48 0x01 0xDF -> ADD RDI, RBX (origen: r_base64)
  0x48 0x01 0xCF -> ADD RDI, RCX (origen: r_contador64)
  0x48 0x01 0xD7 -> ADD RDI, RDX (origen: r_datos64)
  0x48 0x01 0xF7 -> ADD RDI, RSI (origen: r_puntero64)
  0x48 0x01 0xFF -> ADD RDI, RDI (origen: r_destino64)
  0x48 0x01 0xE7 -> ADD RDI, RSP (origen: r_pila64)

Destino: r_pila64 (RSP)
  0x48 0x01 0xC4 -> ADD RSP, RAX (origen: r_acumulador64)
  0x48 0x01 0xDC -> ADD RSP, RBX (origen: r_base64)
  0x48 0x01 0xCC -> ADD RSP, RCX (origen: r_contador64)
  0x48 0x01 0xD4 -> ADD RSP, RDX (origen: r_datos64)
  0x48 0x01 0xF4 -> ADD RSP, RSI (origen: r_puntero64)
  0x48 0x01 0xFC -> ADD RSP, RDI (origen: r_destino64)
  0x48 0x01 0xE4 -> ADD RSP, RSP (origen: r_pila64)

6. restar (SUB)

Operandos: 
- Inmediato a Registro: restar <numero>, <registro_destino> (ej. restar 10, r_acumulador64)
- Registro a Registro: restar <registro_origen>, <registro_destino> (ej. restar r_base64, r_acumulador64)

**Registros soportados:** Todos los registros base (`r_acumulador64`... `r_pila64`) y los especiales (`r8_64`... `r15_64`).


Descripción: Resta el valor inmediato o el contenido del registro origen al registro destino, guardando el resultado en el destino. Afecta a los flags de la CPU.

--- MODO INMEDIATO (Inmediato a Registro) ---
Resta un valor numérico (32 bits) directamente al registro.

Registros de 32 bits:
  0x2D + imm32 -> SUB EAX, imm32 (Destino: r_acumulador32)
  0x81 0xEB + imm32 -> SUB EBX, imm32 (Destino: r_base32)

Registros de 64 bits:
  0x48 0x2D + imm32 -> SUB RAX, imm32 (Destino: r_acumulador64)
  0x48 0x81 0xEB + imm32 -> SUB RBX, imm32 (Destino: r_base64)
  0x48 0x81 0xE9 + imm32 -> SUB RCX, imm32 (Destino: r_contador64)
  0x48 0x81 0xEA + imm32 -> SUB RDX, imm32 (Destino: r_datos64)
  0x48 0x81 0xEE + imm32 -> SUB RSI, imm32 (Destino: r_puntero64)
  0x48 0x81 0xEF + imm32 -> SUB RDI, imm32 (Destino: r_destino64)
  0x48 0x81 0xEC + imm32 -> SUB RSP, imm32 (Destino: r_pila64)

--- MODO REGISTRO A REGISTRO (64 bits) ---
Resta el contenido del registro origen al registro destino. Opcode base 0x48 0x29.

Destino: r_acumulador64 (RAX)
  0x48 0x29 0xC0 -> SUB RAX, RAX (origen: r_acumulador64)
  0x48 0x29 0xD8 -> SUB RAX, RBX (origen: r_base64)
  0x48 0x29 0xC8 -> SUB RAX, RCX (origen: r_contador64)
  0x48 0x29 0xD0 -> SUB RAX, RDX (origen: r_datos64)
  0x48 0x29 0xF0 -> SUB RAX, RSI (origen: r_puntero64)
  0x48 0x29 0xF8 -> SUB RAX, RDI (origen: r_destino64)
  0x48 0x29 0xE0 -> SUB RAX, RSP (origen: r_pila64)

Destino: r_base64 (RBX)
  0x48 0x29 0xC3 -> SUB RBX, RAX (origen: r_acumulador64)
  0x48 0x29 0xDB -> SUB RBX, RBX (origen: r_base64)
  0x48 0x29 0xCB -> SUB RBX, RCX (origen: r_contador64)
  0x48 0x29 0xD3 -> SUB RBX, RDX (origen: r_datos64)
  0x48 0x29 0xF3 -> SUB RBX, RSI (origen: r_puntero64)
  0x48 0x29 0xFB -> SUB RBX, RDI (origen: r_destino64)
  0x48 0x29 0xE3 -> SUB RBX, RSP (origen: r_pila64)

Destino: r_contador64 (RCX)
  0x48 0x29 0xC1 -> SUB RCX, RAX (origen: r_acumulador64)
  0x48 0x29 0xD9 -> SUB RCX, RBX (origen: r_base64)
  0x48 0x29 0xC9 -> SUB RCX, RCX (origen: r_contador64)
  0x48 0x29 0xD1 -> SUB RCX, RDX (origen: r_datos64)
  0x48 0x29 0xF1 -> SUB RCX, RSI (origen: r_puntero64)
  0x48 0x29 0xF9 -> SUB RCX, RDI (origen: r_destino64)
  0x48 0x29 0xE1 -> SUB RCX, RSP (origen: r_pila64)

Destino: r_datos64 (RDX)
  0x48 0x29 0xC2 -> SUB RDX, RAX (origen: r_acumulador64)
  0x48 0x29 0xDA -> SUB RDX, RBX (origen: r_base64)
  0x48 0x29 0xCA -> SUB RDX, RCX (origen: r_contador64)
  0x48 0x29 0xD2 -> SUB RDX, RDX (origen: r_datos64)
  0x48 0x29 0xF2 -> SUB RDX, RSI (origen: r_puntero64)
  0x48 0x29 0xFA -> SUB RDX, RDI (origen: r_destino64)
  0x48 0x29 0xE2 -> SUB RDX, RSP (origen: r_pila64)

Destino: r_puntero64 (RSI)
  0x48 0x29 0xC6 -> SUB RSI, RAX (origen: r_acumulador64)
  0x48 0x29 0xDE -> SUB RSI, RBX (origen: r_base64)
  0x48 0x29 0xCE -> SUB RSI, RCX (origen: r_contador64)
  0x48 0x29 0xD6 -> SUB RSI, RDX (origen: r_datos64)
  0x48 0x29 0xF6 -> SUB RSI, RSI (origen: r_puntero64)
  0x48 0x29 0xFE -> SUB RSI, RDI (origen: r_destino64)
  0x48 0x29 0xE6 -> SUB RSI, RSP (origen: r_pila64)

Destino: r_destino64 (RDI)
  0x48 0x29 0xC7 -> SUB RDI, RAX (origen: r_acumulador64)
  0x48 0x29 0xDF -> SUB RDI, RBX (origen: r_base64)
  0x48 0x29 0xCF -> SUB RDI, RCX (origen: r_contador64)
  0x48 0x29 0xD7 -> SUB RDI, RDX (origen: r_datos64)
  0x48 0x29 0xF7 -> SUB RDI, RSI (origen: r_puntero64)
  0x48 0x29 0xFF -> SUB RDI, RDI (origen: r_destino64)
  0x48 0x29 0xE7 -> SUB RDI, RSP (origen: r_pila64)

Destino: r_pila64 (RSP)
  0x48 0x29 0xC4 -> SUB RSP, RAX (origen: r_acumulador64)
  0x48 0x29 0xDC -> SUB RSP, RBX (origen: r_base64)
  0x48 0x29 0xCC -> SUB RSP, RCX (origen: r_contador64)
  0x48 0x29 0xD4 -> SUB RSP, RDX (origen: r_datos64)
  0x48 0x29 0xF4 -> SUB RSP, RSI (origen: r_puntero64)
  0x48 0x29 0xFC -> SUB RSP, RDI (origen: r_destino64)
  0x48 0x29 0xE4 -> SUB RSP, RSP (origen: r_pila64)

7. multiplicar (IMUL)

Operandos: 
- Inmediato a Registro: multiplicar <numero>, <registro_destino> (ej. multiplicar 10, r_acumulador64)
- Registro a Registro: multiplicar <registro_origen>, <registro_destino> (ej. multiplicar r_base64, r_acumulador64)

**Registros soportados:** Todos los registros base (`r_acumulador64`... `r_pila64`) y los especiales (`r8_64`... `r15_64`).


Descripción: Multiplica el valor inmediato (32 bits) o el contenido del registro origen por el registro destino, guardando el resultado en el destino. Afecta a los flags de la CPU (especialmente el de desbordamiento).

--- MODO INMEDIATO (Inmediato a Registro) ---
Multiplica el registro por un valor numérico de 32 bits. Usa el opcode base 0x48 0x69 (IMUL reg, reg, imm32).

Registros de 32 bits:
  0x69 0xC0 + imm32 -> IMUL EAX, EAX, imm32 (Destino: r_acumulador32)
  0x69 0xDB + imm32 -> IMUL EBX, EBX, imm32 (Destino: r_base32)

Registros de 64 bits:
  0x48 0x69 0xC0 + imm32 -> IMUL RAX, RAX, imm32 (Destino: r_acumulador64)
  0x48 0x69 0xDB + imm32 -> IMUL RBX, RBX, imm32 (Destino: r_base64)
  0x48 0x69 0xC9 + imm32 -> IMUL RCX, RCX, imm32 (Destino: r_contador64)
  0x48 0x69 0xD2 + imm32 -> IMUL RDX, RDX, imm32 (Destino: r_datos64)
  0x48 0x69 0xF6 + imm32 -> IMUL RSI, RSI, imm32 (Destino: r_puntero64)
  0x48 0x69 0xFF + imm32 -> IMUL RDI, RDI, imm32 (Destino: r_destino64)
  0x48 0x69 0xE4 + imm32 -> IMUL RSP, RSP, imm32 (Destino: r_pila64)

--- MODO REGISTRO A REGISTRO (64 bits) ---
Multiplica el contenido del registro origen por el registro destino. Opcode base 0x48 0x0F 0xAF.

Destino: r_acumulador64 (RAX)
  0x48 0x0F 0xAF 0xC3 -> RAX * RBX (origen: r_base64)
  0x48 0x0F 0xAF 0xC0 -> RAX * RAX (origen: r_acumulador64)
  0x48 0x0F 0xAF 0xC1 -> RAX * RCX (origen: r_contador64)
  0x48 0x0F 0xAF 0xC2 -> RAX * RDX (origen: r_datos64)
  0x48 0x0F 0xAF 0xC6 -> RAX * RSI (origen: r_puntero64)
  0x48 0x0F 0xAF 0xC7 -> RAX * RDI (origen: r_destino64)
  0x48 0x0F 0xAF 0xC4 -> RAX * RSP (origen: r_pila64)

Destino: r_base64 (RBX)
  0x48 0x0F 0xAF 0xD8 -> RBX * RAX (origen: r_acumulador64)
  0x48 0x0F 0xAF 0xDB -> RBX * RBX (origen: r_base64)
  0x48 0x0F 0xAF 0xD9 -> RBX * RCX (origen: r_contador64)
  0x48 0x0F 0xAF 0xDA -> RBX * RDX (origen: r_datos64)
  0x48 0x0F 0xAF 0xDE -> RBX * RSI (origen: r_puntero64)
  0x48 0x0F 0xAF 0xDF -> RBX * RDI (origen: r_destino64)
  0x48 0x0F 0xAF 0xDC -> RBX * RSP (origen: r_pila64)

Destino: r_contador64 (RCX)
  0x48 0x0F 0xAF 0xC8 -> RCX * RAX (origen: r_acumulador64)
  0x48 0x0F 0xAF 0xCB -> RCX * RBX (origen: r_base64)
  0x48 0x0F 0xAF 0xC9 -> RCX * RCX (origen: r_contador64)
  0x48 0x0F 0xAF 0xCA -> RCX * RDX (origen: r_datos64)
  0x48 0x0F 0xAF 0xCE -> RCX * RSI (origen: r_puntero64)
  0x48 0x0F 0xAF 0xCF -> RCX * RDI (origen: r_destino64)
  0x48 0x0F 0xAF 0xCC -> RCX * RSP (origen: r_pila64)

Destino: r_datos64 (RDX)
  0x48 0x0F 0xAF 0xD0 -> RDX * RAX (origen: r_acumulador64)
  0x48 0x0F 0xAF 0xD3 -> RDX * RBX (origen: r_base64)
  0x48 0x0F 0xAF 0xD1 -> RDX * RCX (origen: r_contador64)
  0x48 0x0F 0xAF 0xD2 -> RDX * RDX (origen: r_datos64)
  0x48 0x0F 0xAF 0xD6 -> RDX * RSI (origen: r_puntero64)
  0x48 0x0F 0xAF 0xD7 -> RDX * RDI (origen: r_destino64)
  0x48 0x0F 0xAF 0xD4 -> RDX * RSP (origen: r_pila64)

Destino: r_puntero64 (RSI)
  0x48 0x0F 0xAF 0xF0 -> RSI * RAX (origen: r_acumulador64)
  0x48 0x0F 0xAF 0xF3 -> RSI * RBX (origen: r_base64)
  0x48 0x0F 0xAF 0xF1 -> RSI * RCX (origen: r_contador64)
  0x48 0x0F 0xAF 0xF2 -> RSI * RDX (origen: r_datos64)
  0x48 0x0F 0xAF 0xF6 -> RSI * RSI (origen: r_puntero64)
  0x48 0x0F 0xAF 0xF7 -> RSI * RDI (origen: r_destino64)
  0x48 0x0F 0xAF 0xF4 -> RSI * RSP (origen: r_pila64)

Destino: r_destino64 (RDI)
  0x48 0x0F 0xAF 0xF8 -> RDI * RAX (origen: r_acumulador64)
  0x48 0x0F 0xAF 0xFB -> RDI * RBX (origen: r_base64)
  0x48 0x0F 0xAF 0xF9 -> RDI * RCX (origen: r_contador64)
  0x48 0x0F 0xAF 0xFA -> RDI * RDX (origen: r_datos64)
  0x48 0x0F 0xAF 0xFE -> RDI * RSI (origen: r_puntero64)
  0x48 0x0F 0xAF 0xFF -> RDI * RDI (origen: r_destino64)
  0x48 0x0F 0xAF 0xFC -> RDI * RSP (origen: r_pila64)

Destino: r_pila64 (RSP)
  0x48 0x0F 0xAF 0xE0 -> RSP * RAX (origen: r_acumulador64)
  0x48 0x0F 0xAF 0xE3 -> RSP * RBX (origen: r_base64)
  0x48 0x0F 0xAF 0xE1 -> RSP * RCX (origen: r_contador64)
  0x48 0x0F 0xAF 0xE2 -> RSP * RDX (origen: r_datos64)
  0x48 0x0F 0xAF 0xE6 -> RSP * RSI (origen: r_puntero64)
  0x48 0x0F 0xAF 0xE7 -> RSP * RDI (origen: r_destino64)
  0x48 0x0F 0xAF 0xE4 -> RSP * RSP (origen: r_pila64)

8. Etiquetas (Definición)

Operandos: Ninguno.

Sintaxis: nombre_etiqueta:

Descripción: Marca una posición específica en el código para que pueda ser referenciada por instrucciones de salto. No genera ningún byte en el archivo binario, es solo una referencia de memoria.

9. saltar (JMP Relativo)

Operandos: Etiqueta (ej. saltar inicio).

Opcode: 0xE9 + int32 (Distancia relativa en bytes).

Descripción: Salta incondicionalmente a la posición de la etiqueta especificada. El ensamblador calcula la distancia en bytes desde el final de la instrucción hasta la etiqueta.
Soporte bidireccional (Backpatching):

Saltos hacia atrás: Se calculan en el momento (la etiqueta ya ha sido leída).

Saltos hacia adelante: Si la etiqueta aún no ha sido leída, el ensamblador escribe un hueco temporal (E9 00 00 00 00), guarda la posición en una lista de pendientes y, al encontrar la etiqueta más adelante, usa fseek para volver al hueco y rellenar la distancia real.

10. comparar (CMP)

Operandos: 
- Inmediato a Registro: comparar <numero>, <registro_destino> (ej. comparar 10, r_acumulador64)
- Registro a Registro: comparar <registro_origen>, <registro_destino> (ej. comparar r_base64, r_acumulador64)

**Registros soportados:** Todos los registros base (`r_acumulador64`... `r_pila64`) y los especiales (`r8_64`... `r15_64`).

Descripción: Resta el operando origen al operando destino, pero **no guarda el resultado**. Su única función es actualizar los flags de la CPU (como Zero Flag, Sign Flag, etc.) para que una instrucción de salto condicional posterior (como `saltar_si_igual` o `saltar_si_mayor`) pueda decidir si saltar o no.

--- MODO INMEDIATO (Inmediato a Registro) ---
Compara el registro con un valor numérico (32 bits).

Registros de 32 bits:
  0x3D + imm32 -> CMP EAX, imm32 (Destino: r_acumulador32)
  0x81 0xFB + imm32 -> CMP EBX, imm32 (Destino: r_base32)

Registros de 64 bits:
  0x48 0x3D + imm32 -> CMP RAX, imm32 (Destino: r_acumulador64)
  0x48 0x81 0xFB + imm32 -> CMP RBX, imm32 (Destino: r_base64)
  0x48 0x81 0xF9 + imm32 -> CMP RCX, imm32 (Destino: r_contador64)
  0x48 0x81 0xFA + imm32 -> CMP RDX, imm32 (Destino: r_datos64)
  0x48 0x81 0xFE + imm32 -> CMP RSI, imm32 (Destino: r_puntero64)
  0x48 0x81 0xFF + imm32 -> CMP RDI, imm32 (Destino: r_destino64)
  0x48 0x81 0xFC + imm32 -> CMP RSP, imm32 (Destino: r_pila64)

--- MODO REGISTRO A REGISTRO (64 bits) ---
Compara el contenido del registro origen con el registro destino. Opcode base 0x48 0x39.

Destino: r_acumulador64 (RAX)
  0x48 0x39 0xD8 -> CMP RAX, RBX (origen: r_base64)
  0x48 0x39 0xC0 -> CMP RAX, RAX (origen: r_acumulador64)
  0x48 0x39 0xC8 -> CMP RAX, RCX (origen: r_contador64)
  0x48 0x39 0xD0 -> CMP RAX, RDX (origen: r_datos64)
  0x48 0x39 0xF0 -> CMP RAX, RSI (origen: r_puntero64)
  0x48 0x39 0xF8 -> CMP RAX, RDI (origen: r_destino64)
  0x48 0x39 0xE0 -> CMP RAX, RSP (origen: r_pila64)

Destino: r_base64 (RBX)
  0x48 0x39 0xC3 -> CMP RBX, RAX (origen: r_acumulador64)
  0x48 0x39 0xDB -> CMP RBX, RBX (origen: r_base64)
  0x48 0x39 0xCB -> CMP RBX, RCX (origen: r_contador64)
  0x48 0x39 0xD3 -> CMP RBX, RDX (origen: r_datos64)
  0x48 0x39 0xF3 -> CMP RBX, RSI (origen: r_puntero64)
  0x48 0x39 0xFB -> CMP RBX, RDI (origen: r_destino64)
  0x48 0x39 0xE3 -> CMP RBX, RSP (origen: r_pila64)

Destino: r_contador64 (RCX)
  0x48 0x39 0xC1 -> CMP RCX, RAX (origen: r_acumulador64)
  0x48 0x39 0xD9 -> CMP RCX, RBX (origen: r_base64)
  0x48 0x39 0xC9 -> CMP RCX, RCX (origen: r_contador64)
  0x48 0x39 0xD1 -> CMP RCX, RDX (origen: r_datos64)
  0x48 0x39 0xF1 -> CMP RCX, RSI (origen: r_puntero64)
  0x48 0x39 0xF9 -> CMP RCX, RDI (origen: r_destino64)
  0x48 0x39 0xE1 -> CMP RCX, RSP (origen: r_pila64)

Destino: r_datos64 (RDX)
  0x48 0x39 0xC2 -> CMP RDX, RAX (origen: r_acumulador64)
  0x48 0x39 0xDA -> CMP RDX, RBX (origen: r_base64)
  0x48 0x39 0xCA -> CMP RDX, RCX (origen: r_contador64)
  0x48 0x39 0xD2 -> CMP RDX, RDX (origen: r_datos64)
  0x48 0x39 0xF2 -> CMP RDX, RSI (origen: r_puntero64)
  0x48 0x39 0xFA -> CMP RDX, RDI (origen: r_destino64)
  0x48 0x39 0xE2 -> CMP RDX, RSP (origen: r_pila64)

Destino: r_puntero64 (RSI)
  0x48 0x39 0xC6 -> CMP RSI, RAX (origen: r_acumulador64)
  0x48 0x39 0xDE -> CMP RSI, RBX (origen: r_base64)
  0x48 0x39 0xCE -> CMP RSI, RCX (origen: r_contador64)
  0x48 0x39 0xD6 -> CMP RSI, RDX (origen: r_datos64)
  0x48 0x39 0xF6 -> CMP RSI, RSI (origen: r_puntero64)
  0x48 0x39 0xFE -> CMP RSI, RDI (origen: r_destino64)
  0x48 0x39 0xE6 -> CMP RSI, RSP (origen: r_pila64)

Destino: r_destino64 (RDI)
  0x48 0x39 0xC7 -> CMP RDI, RAX (origen: r_acumulador64)
  0x48 0x39 0xDF -> CMP RDI, RBX (origen: r_base64)
  0x48 0x39 0xCF -> CMP RDI, RCX (origen: r_contador64)
  0x48 0x39 0xD7 -> CMP RDI, RDX (origen: r_datos64)
  0x48 0x39 0xF7 -> CMP RDI, RSI (origen: r_puntero64)
  0x48 0x39 0xFF -> CMP RDI, RDI (origen: r_destino64)
  0x48 0x39 0xE7 -> CMP RDI, RSP (origen: r_pila64)

Destino: r_pila64 (RSP)
  0x48 0x39 0xC4 -> CMP RSP, RAX (origen: r_acumulador64)
  0x48 0x39 0xDC -> CMP RSP, RBX (origen: r_base64)
  0x48 0x39 0xCC -> CMP RSP, RCX (origen: r_contador64)
  0x48 0x39 0xD4 -> CMP RSP, RDX (origen: r_datos64)
  0x48 0x39 0xF4 -> CMP RSP, RSI (origen: r_puntero64)
  0x48 0x39 0xFC -> CMP RSP, RDI (origen: r_destino64)
  0x48 0x39 0xE4 -> CMP RSP, RSP (origen: r_pila64)

11. saltar_si_igual (JE)
Operandos: Etiqueta (ej. saltar_si_igual fin).
Opcode: 0x0F 0x84 + int32 (Distancia relativa de 32 bits).
Descripción: Salta a la etiqueta si la última comparación resultó en igualdad (Zero Flag = 1). Soporta backpatching (saltos hacia adelante y hacia atrás).
Secuencia de bytes generada: 0x0F 0x84 + int32 (distancia calculada).


12. saltar_si_distinto (JNE)
Operandos: Etiqueta (ej. saltar_si_distinto bucle).
Opcode: 0x0F 0x85 + int32 (Distancia relativa de 32 bits).
Descripción: Salta a la etiqueta si la última comparación resultó en desigualdad (Zero Flag = 0). Soporta backpatching.
Secuencia de bytes generada: 0x0F 0x85 + int32 (distancia calculada).

13. llamar (CALL)

Operandos: Etiqueta (ej. llamar mi_funcion).

Opcode: 0xE8 + int32 (Distancia relativa en bytes).

Descripción: Llama a una subrutina. Antes de saltar, la CPU guarda automáticamente la dirección de la siguiente instrucción en la pila (para saber a dónde volver). Se usa junto con volver (RET) para crear funciones. Soporta backpatching.

14. .codigo (Sección de Código)

Descripción: Indica que las siguientes líneas contienen instrucciones ejecutables. Es la sección por defecto.

15. .datos (Sección de Datos)

Descripción: Indica que las siguientes líneas contienen datos inicializados (variables globales, strings, etc.). Estos datos se escriben físicamente en el archivo binario y se cargan en memoria al ejecutar.

16. .constantes (Sección de Constantes)

Descripción: Almacena datos de solo lectura (como strings de texto fijos). Se escriben en el archivo binario, pero el cargador los mapea en una zona de memoria protegida contra escritura.

17. .reservado (Sección de Memoria Reservada / BSS)

Descripción: Reserva espacio en memoria para variables no inicializadas. Esta sección NO ocupa espacio físico en el archivo `.jma` (no se escriben ceros en el disco). El cargador lee el tamaño reservado desde la cabecera y le pide al Sistema Operativo memoria limpia (llena de ceros) usando `mmap`.

18. Directivas de definicion de datos

definir_byte (1 byte): Escribe un valor de 8 bits.

definir_palabra (2 bytes): Escribe un valor de 16 bits (little-endian).

definir_doble (4 bytes): Escribe un valor de 32 bits (little-endian).

definir_cuadruple (8 bytes): Escribe un valor de 64 bits (little-endian).

19. Directivas de reserva de datos

reservar_byte (1 bytes): Reserva N bytes en cero.

reservar_palabra (2 bytes): Reserva N palabras (N*2 bytes) en cero.

reservar_doble (4 bytes): Reserva N dobles palabras (N*4 bytes) en cero.

reservar_cuadruple (8 bytes): Reserva N cuádruples palabras (N*8 bytes) en cero.


20. cargar_direccion (LEA)

Operandos: Etiqueta, Registro (ej. cargar_direccion mensaje, r_base64).

Descripción: Carga la dirección de memoria relativa (RIP-relative) de una etiqueta en un registro. Se usa para obtener punteros a strings o buffers, ya que no copia el contenido de la etiqueta, sino su posición en memoria.

Opcode base 0x48 0x8D:

0x48 0x8D 0x05 + int32 -> LEA RAX, [RIP + disp32] (Destino: r_acumulador64)

0x48 0x8D 0x1D + int32 -> LEA RBX, [RIP + disp32] (Destino: r_base64)

Descripción de la distancia: El valor int32 es la distancia en bytes desde el final de la instrucción hasta la etiqueta. Soporta backpatching si la etiqueta está más abajo en el código.


21. dividir (DIV)

Operandos: Registro (ej. dividir r_datos64).

Descripción: Divide el valor de RDX:RAX entre el registro especificado. La instrucción limpia RDX a cero antes de dividir para que el dividendo sea solo el valor de RAX. El cociente se guarda en RAX y el resto en RDX.

**Registros soportados:** Todos los registros base (`r_acumulador64`... `r_pila64`) y los especiales (`r8_64`... `r15_64`).

Secuencia de bytes generada (ej. dividir r_datos64):

48 31 D2 -> XOR RDX, RDX (Limpia el resto).

48 F7 F2 -> DIV RDX (Divide RAX entre RDX).

Registros soportados como divisor:

r_acumulador64 -> 48 F7 F0 (DIV RAX)

r_base64 -> 48 F7 F3 (DIV RBX)

r_contador64 -> 48 F7 F1 (DIV RCX)

r_datos64 -> 48 F7 F2 (DIV RDX)

r_puntero64 -> 48 F7 F6 (DIV RSI)

r_destino64 -> 48 F7 F7 (DIV RDI)

22. o_exclusivo (XOR)

Operandos: Registro_origen, Registro_destino (ej. o_exclusivo r_base64, r_acumulador64).

Descripción: Realiza la operación "O exclusiva" (XOR) bit a bit entre el registro origen y el registro destino, guardando el resultado en el destino. 
Nota importante: No acepta valores inmediatos (números), solo registros. Si usas el mismo registro como origen y destino (ej. o_exclusivo r_acumulador64, r_acumulador64), el registro se limpiará a cero (se pone a 0), lo cual es muy útil para inicializar variables.

Opcode base 0x48 0x31 (XOR de 64 bits):

Destino: r_acumulador64 (RAX)
  0x48 0x31 0xD8 -> XOR RAX, RBX (origen: r_base64)
  0x48 0x31 0xC0 -> XOR RAX, RAX (origen: r_acumulador64 - limpiar)
  0x48 0x31 0xC8 -> XOR RAX, RCX (origen: r_contador64)
  0x48 0x31 0xD0 -> XOR RAX, RDX (origen: r_datos64)
  0x48 0x31 0xF0 -> XOR RAX, RSI (origen: r_puntero64)
  0x48 0x31 0xF8 -> XOR RAX, RDI (origen: r_destino64)

Destino: r_base64 (RBX)
  0x48 0x31 0xC3 -> XOR RBX, RAX (origen: r_acumulador64)
  0x48 0x31 0xDB -> XOR RBX, RBX (origen: r_base64 - limpiar)
  0x48 0x31 0xCB -> XOR RBX, RCX (origen: r_contador64)
  0x48 0x31 0xD3 -> XOR RBX, RDX (origen: r_datos64)
  0x48 0x31 0xF3 -> XOR RBX, RSI (origen: r_puntero64)
  0x48 0x31 0xFB -> XOR RBX, RDI (origen: r_destino64)

Destino: r_contador64 (RCX)
  0x48 0x31 0xC1 -> XOR RCX, RAX (origen: r_acumulador64)
  0x48 0x31 0xD9 -> XOR RCX, RBX (origen: r_base64)
  0x48 0x31 0xC9 -> XOR RCX, RCX (origen: r_contador64 - limpiar)
  0x48 0x31 0xD1 -> XOR RCX, RDX (origen: r_datos64)
  0x48 0x31 0xF1 -> XOR RCX, RSI (origen: r_puntero64)
  0x48 0x31 0xF9 -> XOR RCX, RDI (origen: r_destino64)

Destino: r_datos64 (RDX)
  0x48 0x31 0xC2 -> XOR RDX, RAX (origen: r_acumulador64)
  0x48 0x31 0xDA -> XOR RDX, RBX (origen: r_base64)
  0x48 0x31 0xCA -> XOR RDX, RCX (origen: r_contador64)
  0x48 0x31 0xD2 -> XOR RDX, RDX (origen: r_datos64 - limpiar)
  0x48 0x31 0xF2 -> XOR RDX, RSI (origen: r_puntero64)
  0x48 0x31 0xFA -> XOR RDX, RDI (origen: r_destino64)

Destino: r_puntero64 (RSI)
  0x48 0x31 0xC6 -> XOR RSI, RAX (origen: r_acumulador64)
  0x48 0x31 0xDE -> XOR RSI, RBX (origen: r_base64)
  0x48 0x31 0xCE -> XOR RSI, RCX (origen: r_contador64)
  0x48 0x31 0xD6 -> XOR RSI, RDX (origen: r_datos64)
  0x48 0x31 0xF6 -> XOR RSI, RSI (origen: r_puntero64 - limpiar)
  0x48 0x31 0xFE -> XOR RSI, RDI (origen: r_destino64)

Destino: r_destino64 (RDI)
  0x48 0x31 0xC7 -> XOR RDI, RAX (origen: r_acumulador64)
  0x48 0x31 0xDF -> XOR RDI, RBX (origen: r_base64)
  0x48 0x31 0xCF -> XOR RDI, RCX (origen: r_contador64)
  0x48 0x31 0xD7 -> XOR RDI, RDX (origen: r_datos64)
  0x48 0x31 0xF7 -> XOR RDI, RSI (origen: r_puntero64)
  0x48 0x31 0xFF -> XOR RDI, RDI (origen: r_destino64 - limpiar)

Destino: r_pila64 (RSP)
  0x48 0x31 0xC4 -> XOR RSP, RAX (origen: r_acumulador64)
  0x48 0x31 0xDC -> XOR RSP, RBX (origen: r_base64)
  0x48 0x31 0xCC -> XOR RSP, RCX (origen: r_contador64)
  0x48 0x31 0xD4 -> XOR RSP, RDX (origen: r_datos64)
  0x48 0x31 0xF4 -> XOR RSP, RSI (origen: r_puntero64)
  0x48 0x31 0xFC -> XOR RSP, RDI (origen: r_destino64)
  0x48 0x31 0xE4 -> XOR RSP, RSP (origen: r_pila64 - limpiar)

23. guardar_puntero (MOV [reg + offset], reg)

Operandos: Registro_origen, [Registro_direccion + offset] (ej. guardar_puntero r_acumulador64, [r_base64+8]).

Descripción: Guarda el contenido de un registro de 64 bits en la dirección de memoria apuntada por otro registro, permitiendo sumar o restar un desplazamiento (offset). Es fundamental para escribir en arrays o estructuras de datos.
El ensamblador detecta el signo '+' o '-' y calcula el desplazamiento (disp32). Para activar este modo, suma 0x80 al byte ModR/M base.

Opcode base 0x48 0x89 (MOV de 64 bits):

[Sin offset: MOV [RDI], RAX -> 0x48 0x89 0x07]
[Con offset: MOV [RDI + 8], RAX -> 0x48 0x89 0x87 0x08 0x00 0x00 0x00]

[ADVERTENCIA CRÍTICA]
Esta instrucción escribe 8 bytes (64 bits). Si se usa para escribir caracteres (bytes) en un buffer, los 7 bytes posteriores se sobrescribirán con ceros. Usar 'guardar_byte_puntero' para texto.

24. guardar_byte_puntero (MOV BYTE PTR [reg + offset], reg8)

Operandos: Registro_origen, [Registro_direccion + offset] (ej. guardar_byte_puntero r_acumulador64, [r_base64+1]).

Descripción: Guarda únicamente el byte menos significativo (8 bits) del registro de origen en la dirección de memoria especificada, con soporte completo para desplazamientos (offsets). 
Es la instrucción definitiva para construir strings carácter a carácter sin corromper los bytes adyacentes.

Opcode base 0x88 (MOV r/m8, r8):
Ejemplo sin offset: guardar_byte_puntero r_acumulador64, [r_base64]
  -> 0x88 0x03
Ejemplo con offset: guardar_byte_puntero r_acumulador64, [r_base64+1]
  -> 0x88 0x43 0x01 0x00 0x00 0x00

[Nota]: Esta instrucción soporta la matriz completa de 7x7 registros base y registros origen, más la lógica de offset (ModR/M | 0x80).

25. saltar_si_mayor (JG)

Operandos: Etiqueta (ej. saltar_si_mayor fin).

Opcode: 0x0F 0x8F + int32 (Distancia relativa de 32 bits).

Descripción: Salta a la etiqueta si la última comparación resultó en que el operando destino es estrictamente mayor que el origen (usando comparación con signo). Soporta backpatching.

26. saltar_si_menor (JL)

Operandos: Etiqueta (ej. saltar_si_menor bucle).

Opcode: 0x0F 0x8C + int32 (Distancia relativa de 32 bits).

Descripción: Salta a la etiqueta si la última comparación resultó en que el operando destino es estrictamente menor que el origen. Soporta backpatching.

27. saltar_si_mayor_o_igual (JGE)

Operandos: Etiqueta.

Opcode: 0x0F 0x8D + int32.

Descripción: Salta a la etiqueta si el destino es mayor o igual que el origen. Soporta backpatching.

28. saltar_si_menor_o_igual (JLE)

Operandos: Etiqueta.

Opcode: 0x0F 0x8E + int32.

Descripción: Salta a la etiqueta si el destino es menor o igual que el origen. Soporta backpatching.

29. guardar_indirecto (MOV [reg], reg)

Operandos: Registro_origen, [Registro_direccion] (ej. guardar_indirecto r_acumulador64, [r_puntero64]).

Descripción: Guarda el contenido de un registro de 64 bits en la dirección de memoria apuntada por otro registro. 
Nota: Esta instrucción es funcionalmente idéntica a guardar_puntero, pero se ofrece con un nombre alternativo para mejorar la legibilidad del código fuente en determinados contextos (por ejemplo, al escribir a través de punteros dobles o al manejar estructuras de datos).

Opcode base 0x48 0x89 (MOV de 64 bits):
Escribe 8 bytes (64 bits) en memoria.

Combinaciones soportadas (Registro de dirección -> Registro de origen):

Si la dirección está en r_puntero64 (RSI):
  0x48 0x89 0x06 -> MOV [RSI], RAX
  0x48 0x89 0x1E -> MOV [RSI], RBX
  0x48 0x89 0x0E -> MOV [RSI], RCX
  0x48 0x89 0x16 -> MOV [RSI], RDX
  0x48 0x89 0x36 -> MOV [RSI], RSI
  0x48 0x89 0x3E -> MOV [RSI], RDI
  0x48 0x89 0x26 -> MOV [RSI], RSP

Si la dirección está en r_destino64 (RDI):
  0x48 0x89 0x07 -> MOV [RDI], RAX
  0x48 0x89 0x1F -> MOV [RDI], RBX
  0x48 0x89 0x0F -> MOV [RDI], RCX
  0x48 0x89 0x17 -> MOV [RDI], RDX
  0x48 0x89 0x37 -> MOV [RDI], RSI
  0x48 0x89 0x3F -> MOV [RDI], RDI
  0x48 0x89 0x27 -> MOV [RDI], RSP

Si la dirección está en r_acumulador64 (RAX):
  0x48 0x89 0x00 -> MOV [RAX], RAX
  0x48 0x89 0x18 -> MOV [RAX], RBX
  0x48 0x89 0x08 -> MOV [RAX], RCX
  0x48 0x89 0x10 -> MOV [RAX], RDX
  0x48 0x89 0x30 -> MOV [RAX], RSI
  0x48 0x89 0x38 -> MOV [RAX], RDI
  0x48 0x89 0x20 -> MOV [RAX], RSP

Si la dirección está en r_base64 (RBX):
  0x48 0x89 0x03 -> MOV [RBX], RAX
  0x48 0x89 0x1B -> MOV [RBX], RBX
  0x48 0x89 0x0B -> MOV [RBX], RCX
  0x48 0x89 0x13 -> MOV [RBX], RDX
  0x48 0x89 0x33 -> MOV [RBX], RSI
  0x48 0x89 0x3B -> MOV [RBX], RDI
  0x48 0x89 0x23 -> MOV [RBX], RSP

Si la dirección está en r_contador64 (RCX):
  0x48 0x89 0x01 -> MOV [RCX], RAX
  0x48 0x89 0x19 -> MOV [RCX], RBX
  0x48 0x89 0x09 -> MOV [RCX], RCX
  0x48 0x89 0x11 -> MOV [RCX], RDX
  0x48 0x89 0x31 -> MOV [RCX], RSI
  0x48 0x89 0x39 -> MOV [RCX], RDI
  0x48 0x89 0x21 -> MOV [RCX], RSP

Si la dirección está en r_datos64 (RDX):
  0x48 0x89 0x02 -> MOV [RDX], RAX
  0x48 0x89 0x1A -> MOV [RDX], RBX
  0x48 0x89 0x0A -> MOV [RDX], RCX
  0x48 0x89 0x12 -> MOV [RDX], RDX
  0x48 0x89 0x32 -> MOV [RDX], RSI
  0x48 0x89 0x3A -> MOV [RDX], RDI
  0x48 0x89 0x22 -> MOV [RDX], RSP

Si la dirección está en r_pila64 (RSP):
  0x48 0x89 0x04 -> MOV [RSP], RAX
  0x48 0x89 0x1C -> MOV [RSP], RBX
  0x48 0x89 0x0C -> MOV [RSP], RCX
  0x48 0x89 0x14 -> MOV [RSP], RDX
  0x48 0x89 0x34 -> MOV [RSP], RSI
  0x48 0x89 0x3C -> MOV [RSP], RDI
  0x48 0x89 0x24 -> MOV [RSP], RSP

[ADVERTENCIA]: Al igual que guardar_puntero, esta instrucción escribe 64 bits (8 bytes). Si se usa con buffers de bytes (como strings), sobrescribirá los 7 bytes siguientes a la dirección. Para escribir un solo byte, usar 'guardar_byte_puntero'.

30. desplazar_izquierda (SHL)

Operandos: 
- Inmediato a Registro: desplazar_izquierda <numero>, <registro_destino> (ej. desplazar_izquierda 3, r_acumulador64)
- Registro a Registro: desplazar_izquierda r_contador8, <registro_destino> (ej. desplazar_izquierda r_contador8, r_base64)

Todos los registros soportados.

Descripción: Desplaza los bits del registro destino hacia la izquierda. Esto equivale a multiplicar el valor por potencias de 2. 
Nota sobre el origen: La arquitectura x86_64 exige que el registro que indica la cantidad de desplazamiento sea obligatoriamente 'r_contador8' (CL, los 8 bits bajos de RCX).

MODO INMEDIATO:
Desplaza por una cantidad fija (inmediato de 8 bits):
  0x48 0xC1 0xE0 + imm8 -> SHL RAX, imm8 (Destino: r_acumulador64)
  0x48 0xC1 0xE3 + imm8 -> SHL RBX, imm8 (Destino: r_base64)
  0x48 0xC1 0xE1 + imm8 -> SHL RCX, imm8 (Destino: r_contador64)
  0x48 0xC1 0xE2 + imm8 -> SHL RDX, imm8 (Destino: r_datos64)
  0x48 0xC1 0xE6 + imm8 -> SHL RSI, imm8 (Destino: r_puntero64)
  0x48 0xC1 0xE7 + imm8 -> SHL RDI, imm8 (Destino: r_destino64)
  0x48 0xC1 0xE4 + imm8 -> SHL RSP, imm8 (Destino: r_pila64)

MODO REGISTRO A REGISTRO (El origen SIEMPRE es r_contador8 / CL):
  0x48 0xD3 0xE0 -> SHL RAX, CL (Destino: r_acumulador64)
  0x48 0xD3 0xE3 -> SHL RBX, CL (Destino: r_base64)
  0x48 0xD3 0xE1 -> SHL RCX, CL (Destino: r_contador64)
  0x48 0xD3 0xE2 -> SHL RDX, CL (Destino: r_datos64)
  0x48 0xD3 0xE6 -> SHL RSI, CL (Destino: r_puntero64)
  0x48 0xD3 0xE7 -> SHL RDI, CL (Destino: r_destino64)
  0x48 0xD3 0xE4 -> SHL RSP, CL (Destino: r_pila64)


31. desplazar_derecha (SHR)

Operandos: 
- Inmediato a Registro: desplazar_derecha <numero>, <registro_destino> (ej. desplazar_derecha 2, r_acumulador64)
- Registro a Registro: desplazar_derecha r_contador8, <registro_destino> (ej. desplazar_derecha r_contador8, r_base64)

Todos los registros soportados.

Descripción: Desplaza los bits del registro destino hacia la derecha. Esto equivale a dividir el valor por potencias de 2 (de forma entera y sin signo). 
Nota sobre el origen: Al igual que con el desplazamiento a la izquierda, el hardware obliga a que el registro contador sea 'r_contador8' (CL).

MODO INMEDIATO:
Desplaza por una cantidad fija (inmediato de 8 bits):
  0x48 0xC1 0xE8 + imm8 -> SHR RAX, imm8 (Destino: r_acumulador64)
  0x48 0xC1 0xEB + imm8 -> SHR RBX, imm8 (Destino: r_base64)
  0x48 0xC1 0xE9 + imm8 -> SHR RCX, imm8 (Destino: r_contador64)
  0x48 0xC1 0xEA + imm8 -> SHR RDX, imm8 (Destino: r_datos64)
  0x48 0xC1 0xEE + imm8 -> SHR RSI, imm8 (Destino: r_puntero64)
  0x48 0xC1 0xEF + imm8 -> SHR RDI, imm8 (Destino: r_destino64)
  0x48 0xC1 0xEC + imm8 -> SHR RSP, imm8 (Destino: r_pila64)

MODO REGISTRO A REGISTRO (El origen SIEMPRE es r_contador8 / CL):
  0x48 0xD3 0xE8 -> SHR RAX, CL (Destino: r_acumulador64)
  0x48 0xD3 0xEB -> SHR RBX, CL (Destino: r_base64)
  0x48 0xD3 0xE9 -> SHR RCX, CL (Destino: r_contador64)
  0x48 0xD3 0xEA -> SHR RDX, CL (Destino: r_datos64)
  0x48 0xD3 0xEE -> SHR RSI, CL (Destino: r_puntero64)
  0x48 0xD3 0xEF -> SHR RDI, CL (Destino: r_destino64)
  0x48 0xD3 0xEC -> SHR RSP, CL (Destino: r_pila64)

32. y (AND - Y Lógico)

Operandos: 
- Inmediato a Registro: y <numero>, <registro_destino> (ej. y 255, r_acumulador64)
- Registro a Registro: y <registro_origen>, <registro_destino> (ej. y r_base64, r_acumulador64)

Descripción: Realiza la operación lógica AND (Y) bit a bit entre el origen y el destino, guardando el resultado en el destino. Se usa comúnmente para aplicar máscaras de bits (por ejemplo, para aislar los bits menos significativos).

--- MODO INMEDIATO (Inmediato a Registro) ---
Realiza la operación AND con un valor numérico (32 bits) directamente al registro.

Registros de 64 bits:
  0x48 0x25 + imm32 -> AND RAX, imm32 (Destino: r_acumulador64)
  0x48 0x81 0xE3 + imm32 -> AND RBX, imm32 (Destino: r_base64)
  0x48 0x81 0xE1 + imm32 -> AND RCX, imm32 (Destino: r_contador64)
  0x48 0x81 0xE2 + imm32 -> AND RDX, imm32 (Destino: r_datos64)
  0x48 0x81 0xE6 + imm32 -> AND RSI, imm32 (Destino: r_puntero64)
  0x48 0x81 0xE7 + imm32 -> AND RDI, imm32 (Destino: r_destino64)
  0x48 0x81 0xE4 + imm32 -> AND RSP, imm32 (Destino: r_pila64)

--- MODO REGISTRO A REGISTRO (64 bits) ---
Opcode base 0x48 0x21.

Destino: r_acumulador64 (RAX)
  0x48 0x21 0xD8 -> AND RAX, RBX (origen: r_base64)
  0x48 0x21 0xC0 -> AND RAX, RAX (origen: r_acumulador64)
  0x48 0x21 0xC8 -> AND RAX, RCX (origen: r_contador64)
  0x48 0x21 0xD0 -> AND RAX, RDX (origen: r_datos64)
  0x48 0x21 0xF0 -> AND RAX, RSI (origen: r_puntero64)
  0x48 0x21 0xF8 -> AND RAX, RDI (origen: r_destino64)
  0x48 0x21 0xE0 -> AND RAX, RSP (origen: r_pila64)

Destino: r_base64 (RBX)
  0x48 0x21 0xC3 -> AND RBX, RAX (origen: r_acumulador64)
  0x48 0x21 0xDB -> AND RBX, RBX (origen: r_base64)
  0x48 0x21 0xCB -> AND RBX, RCX (origen: r_contador64)
  0x48 0x21 0xD3 -> AND RBX, RDX (origen: r_datos64)
  0x48 0x21 0xF3 -> AND RBX, RSI (origen: r_puntero64)
  0x48 0x21 0xFB -> AND RBX, RDI (origen: r_destino64)
  0x48 0x21 0xE3 -> AND RBX, RSP (origen: r_pila64)

Destino: r_contador64 (RCX)
  0x48 0x21 0xC1 -> AND RCX, RAX (origen: r_acumulador64)
  0x48 0x21 0xD9 -> AND RCX, RBX (origen: r_base64)
  0x48 0x21 0xC9 -> AND RCX, RCX (origen: r_contador64)
  0x48 0x21 0xD1 -> AND RCX, RDX (origen: r_datos64)
  0x48 0x21 0xF1 -> AND RCX, RSI (origen: r_puntero64)
  0x48 0x21 0xF9 -> AND RCX, RDI (origen: r_destino64)
  0x48 0x21 0xE1 -> AND RCX, RSP (origen: r_pila64)

Destino: r_datos64 (RDX)
  0x48 0x21 0xC2 -> AND RDX, RAX (origen: r_acumulador64)
  0x48 0x21 0xDA -> AND RDX, RBX (origen: r_base64)
  0x48 0x21 0xCA -> AND RDX, RCX (origen: r_contador64)
  0x48 0x21 0xD2 -> AND RDX, RDX (origen: r_datos64)
  0x48 0x21 0xF2 -> AND RDX, RSI (origen: r_puntero64)
  0x48 0x21 0xFA -> AND RDX, RDI (origen: r_destino64)
  0x48 0x21 0xE2 -> AND RDX, RSP (origen: r_pila64)

Destino: r_puntero64 (RSI)
  0x48 0x21 0xC6 -> AND RSI, RAX (origen: r_acumulador64)
  0x48 0x21 0xDE -> AND RSI, RBX (origen: r_base64)
  0x48 0x21 0xCE -> AND RSI, RCX (origen: r_contador64)
  0x48 0x21 0xD6 -> AND RSI, RDX (origen: r_datos64)
  0x48 0x21 0xF6 -> AND RSI, RSI (origen: r_puntero64)
  0x48 0x21 0xFE -> AND RSI, RDI (origen: r_destino64)
  0x48 0x21 0xE6 -> AND RSI, RSP (origen: r_pila64)

Destino: r_destino64 (RDI)
  0x48 0x21 0xC7 -> AND RDI, RAX (origen: r_acumulador64)
  0x48 0x21 0xDF -> AND RDI, RBX (origen: r_base64)
  0x48 0x21 0xCF -> AND RDI, RCX (origen: r_contador64)
  0x48 0x21 0xD7 -> AND RDI, RDX (origen: r_datos64)
  0x48 0x21 0xF7 -> AND RDI, RSI (origen: r_puntero64)
  0x48 0x21 0xFF -> AND RDI, RDI (origen: r_destino64)
  0x48 0x21 0xE7 -> AND RDI, RSP (origen: r_pila64)

Destino: r_pila64 (RSP)
  0x48 0x21 0xC4 -> AND RSP, RAX (origen: r_acumulador64)
  0x48 0x21 0xDC -> AND RSP, RBX (origen: r_base64)
  0x48 0x21 0xCC -> AND RSP, RCX (origen: r_contador64)
  0x48 0x21 0xD4 -> AND RSP, RDX (origen: r_datos64)
  0x48 0x21 0xF4 -> AND RSP, RSI (origen: r_puntero64)
  0x48 0x21 0xFC -> AND RSP, RDI (origen: r_destino64)
  0x48 0x21 0xE4 -> AND RSP, RSP (origen: r_pila64)


33. o (OR - O Lógico)

Operandos: 
- Inmediato a Registro: o <numero>, <registro_destino> (ej. o 128, r_acumulador64)
- Registro a Registro: o <registro_origen>, <registro_destino> (ej. o r_base64, r_acumulador64)

Descripción: Realiza la operación lógica OR (O) bit a bit entre el origen y el destino, guardando el resultado en el destino. Se usa comúnmente para encender bits específicos (ponerlos a 1).

--- MODO INMEDIATO (Inmediato a Registro) ---
Realiza la operación OR con un valor numérico (32 bits) directamente al registro.

Registros de 64 bits:
  0x48 0x0D + imm32 -> OR RAX, imm32 (Destino: r_acumulador64)
  0x48 0x81 0xCB + imm32 -> OR RBX, imm32 (Destino: r_base64)
  0x48 0x81 0xC9 + imm32 -> OR RCX, imm32 (Destino: r_contador64)
  0x48 0x81 0xCA + imm32 -> OR RDX, imm32 (Destino: r_datos64)
  0x48 0x81 0xCE + imm32 -> OR RSI, imm32 (Destino: r_puntero64)
  0x48 0x81 0xCF + imm32 -> OR RDI, imm32 (Destino: r_destino64)
  0x48 0x81 0xCC + imm32 -> OR RSP, imm32 (Destino: r_pila64)

--- MODO REGISTRO A REGISTRO (64 bits) ---
Opcode base 0x48 0x09.

Destino: r_acumulador64 (RAX)
  0x48 0x09 0xD8 -> OR RAX, RBX (origen: r_base64)
  0x48 0x09 0xC0 -> OR RAX, RAX (origen: r_acumulador64)
  0x48 0x09 0xC8 -> OR RAX, RCX (origen: r_contador64)
  0x48 0x09 0xD0 -> OR RAX, RDX (origen: r_datos64)
  0x48 0x09 0xF0 -> OR RAX, RSI (origen: r_puntero64)
  0x48 0x09 0xF8 -> OR RAX, RDI (origen: r_destino64)
  0x48 0x09 0xE0 -> OR RAX, RSP (origen: r_pila64)

Destino: r_base64 (RBX)
  0x48 0x09 0xC3 -> OR RBX, RAX (origen: r_acumulador64)
  0x48 0x09 0xDB -> OR RBX, RBX (origen: r_base64)
  0x48 0x09 0xCB -> OR RBX, RCX (origen: r_contador64)
  0x48 0x09 0xD3 -> OR RBX, RDX (origen: r_datos64)
  0x48 0x09 0xF3 -> OR RBX, RSI (origen: r_puntero64)
  0x48 0x09 0xFB -> OR RBX, RDI (origen: r_destino64)
  0x48 0x09 0xE3 -> OR RBX, RSP (origen: r_pila64)

Destino: r_contador64 (RCX)
  0x48 0x09 0xC1 -> OR RCX, RAX (origen: r_acumulador64)
  0x48 0x09 0xD9 -> OR RCX, RBX (origen: r_base64)
  0x48 0x09 0xC9 -> OR RCX, RCX (origen: r_contador64)
  0x48 0x09 0xD1 -> OR RCX, RDX (origen: r_datos64)
  0x48 0x09 0xF1 -> OR RCX, RSI (origen: r_puntero64)
  0x48 0x09 0xF9 -> OR RCX, RDI (origen: r_destino64)
  0x48 0x09 0xE1 -> OR RCX, RSP (origen: r_pila64)

Destino: r_datos64 (RDX)
  0x48 0x09 0xC2 -> OR RDX, RAX (origen: r_acumulador64)
  0x48 0x09 0xDA -> OR RDX, RBX (origen: r_base64)
  0x48 0x09 0xCA -> OR RDX, RCX (origen: r_contador64)
  0x48 0x09 0xD2 -> OR RDX, RDX (origen: r_datos64)
  0x48 0x09 0xF2 -> OR RDX, RSI (origen: r_puntero64)
  0x48 0x09 0xFA -> OR RDX, RDI (origen: r_destino64)
  0x48 0x09 0xE2 -> OR RDX, RSP (origen: r_pila64)

Destino: r_puntero64 (RSI)
  0x48 0x09 0xC6 -> OR RSI, RAX (origen: r_acumulador64)
  0x48 0x09 0xDE -> OR RSI, RBX (origen: r_base64)
  0x48 0x09 0xCE -> OR RSI, RCX (origen: r_contador64)
  0x48 0x09 0xD6 -> OR RSI, RDX (origen: r_datos64)
  0x48 0x09 0xF6 -> OR RSI, RSI (origen: r_puntero64)
  0x48 0x09 0xFE -> OR RSI, RDI (origen: r_destino64)
  0x48 0x09 0xE6 -> OR RSI, RSP (origen: r_pila64)

Destino: r_destino64 (RDI)
  0x48 0x09 0xC7 -> OR RDI, RAX (origen: r_acumulador64)
  0x48 0x09 0xDF -> OR RDI, RBX (origen: r_base64)
  0x48 0x09 0xCF -> OR RDI, RCX (origen: r_contador64)
  0x48 0x09 0xD7 -> OR RDI, RDX (origen: r_datos64)
  0x48 0x09 0xF7 -> OR RDI, RSI (origen: r_puntero64)
  0x48 0x09 0xFF -> OR RDI, RDI (origen: r_destino64)
  0x48 0x09 0xE7 -> OR RDI, RSP (origen: r_pila64)

Destino: r_pila64 (RSP)
  0x48 0x09 0xC4 -> OR RSP, RAX (origen: r_acumulador64)
  0x48 0x09 0xDC -> OR RSP, RBX (origen: r_base64)
  0x48 0x09 0xCC -> OR RSP, RCX (origen: r_contador64)
  0x48 0x09 0xD4 -> OR RSP, RDX (origen: r_datos64)
  0x48 0x09 0xF4 -> OR RSP, RSI (origen: r_puntero64)
  0x48 0x09 0xFC -> OR RSP, RDI (origen: r_destino64)
  0x48 0x09 0xE4 -> OR RSP, RSP (origen: r_pila64)

34. cargar (MOV reg, [reg + offset] / MOV reg, [etiqueta])

Operandos: 
- Etiqueta a Registro: cargar variable, r_acumulador64
- Memoria Indirecta a Registro: cargar [r_base64+8], r_acumulador64

Descripción: Carga un valor de 64 bits desde la memoria al registro destino. Si se le pasa una etiqueta, usa direccionamiento relativo a la instrucción (RIP-relative, opcode 0x8B 0x05/0x1D). Si se le pasa un registro entre corchetes, usa direccionamiento indirecto con soporte para offsets (sumando 0x80 al ModR/M).

Opcode base 0x48 0x8B (MOV reg, r/m64):

[MODO ETIQUETA - RIP Relative]
0x48 0x8B 0x05 + disp32 -> MOV RAX, [RIP + disp32]
0x48 0x8B 0x1D + disp32 -> MOV RBX, [RIP + disp32]

[MODO INDIRECTO - Con Offset]
Ejemplo: cargar [r_base64+8], r_acumulador64
0x48 0x8B 0x83 0x08 0x00 0x00 0x00 -> MOV RAX, [RBX + 8]

35. guardar_doble_puntero (MOV DWORD PTR [reg + offset], reg32)

Operandos: Registro_origen_32, [Registro_direccion + offset] (ej. guardar_doble_puntero r_acumulador32, [r_base64+4]).

Descripción: Guarda 32 bits (4 bytes) del registro de origen en la dirección de memoria apuntada por el registro base, con soporte para desplazamientos (offsets). Es fundamental para manejar arrays de enteros (int) o estructuras de datos.
A diferencia de la versión de 64 bits, NO usa el prefijo REX (0x48).

Opcode base 0x89 (MOV r/m32, r32):
Ejemplo sin offset: guardar_doble_puntero r_acumulador32, [r_base64] 
  -> 0x89 0x03
Ejemplo con offset: guardar_doble_puntero r_acumulador32, [r_base64+4]
  -> 0x89 0x83 0x04 0x00 0x00 0x00

[Nota Técnica sobre Offsets]: 
Para activar el direccionamiento con desplazamiento, el ensamblador coge el byte ModR/M base (ej. 0x03) y le aplica un OR a nivel de bits con 0x80 (0x03 | 0x80 = 0x83). Eso le indica a la CPU que los siguientes 4 bytes son el offset (disp32).

36. cargar_doble_puntero (MOV reg32, DWORD PTR [reg + offset])

Operandos: [Registro_direccion + offset], Registro_destino_32 (ej. cargar_doble_puntero [r_base64+4], r_acumulador32).

Descripción: Carga 32 bits (4 bytes) desde la dirección de memoria apuntada por el registro base (con soporte para offsets) hacia el registro destino. 
Ideal para leer enteros de memoria.
A diferencia de la versión de 64 bits, NO usa el prefijo REX (0x48).

Opcode base 0x8B (MOV r32, r/m32):
Ejemplo sin offset: cargar_doble_puntero [r_base64], r_acumulador32
  -> 0x8B 0x03
Ejemplo con offset: cargar_doble_puntero [r_base64+4], r_acumulador32
  -> 0x8B 0x83 0x04 0x00 0x00 0x00

## Instrucciones Vectoriales SSE (128 bits)

### 37. copiar_vector (MOVAPS / MOVUPS)

**Operando Registro a Registro:** `copiar_vector xmm_origen, xmm_destino`

**Descripción:** Copia 4 floats (16 bytes) entre registros vectoriales. En modo registro a registro usa el opcode `MOVAPS` (alineado).

**Opcode base:** `0F 28 /r` (MOVAPS reg, reg)

**Ejemplo:** `copiar_vector xmm1_128, xmm0_128` -> 0F 28 C1


**Operando Memoria a Registro:** `copiar_vector [registro_base + offset], xmm_destino`

**Descripción:** Carga 4 floats desde memoria hacia un registro vectorial. Usa `MOVUPS` (no alineado) por seguridad, ya que los tensores en el heap no siempre están alineados a 16 bytes.

**Opcode base:** `0F 10 /r` (MOVUPS reg, r/m128)

**Ejemplo sin offset:** `copiar_vector [r_puntero64], xmm0_128` -> 0F 10 06


**Ejemplo con offset:** `copiar_vector [r_puntero64 + 16], xmm0_128` -> 0F 10 46 10


**Operando Registro a Memoria:** `copiar_vector xmm_origen, [registro_base + offset]`

**Descripción:** Guarda 4 floats desde un registro vectorial hacia memoria.

**Opcode base:** `0F 11 /r` (MOVUPS r/m128, reg)

**Ejemplo:** `copiar_vector xmm0_128, [r_puntero64]` -> 0F 11 06

**[Nota Técnica sobre ModR/M vectorial]:**
El campo `reg` del byte ModR/M contiene el ID del registro XMM (0-15), y el campo `r/m` contiene el registro base de memoria. Se usa el prefijo REX.R (0x04) para registros xmm8-xmm15 y REX.B (0x01) para bases r8-r15. No se usa REX.W (0x08) porque SSE no opera en modo 64 bits.

---

### 38. cargar_vector (MOVUPS memoria → registro)

**Operando:** `cargar_vector [registro_base + offset], xmm_destino`

**Descripción:** Carga 4 floats (16 bytes) desde la dirección de memoria apuntada por el registro base (con soporte para offsets) hacia el registro vectorial destino. Es la instrucción fundamental para traer tensores desde el heap o la sección `.datos` a los registros SIMD.

**Opcode base:** `0F 10 /r` (MOVUPS xmm, r/m128)

**Ejemplo sin offset:** `cargar_vector [r_puntero64], xmm0_128` -> 0F 10 06


**Ejemplo con offset:** `cargar_vector [r_puntero64 + 32], xmm2_128` -> 0F 10 56 20


**[Nota Técnica]:**
Requiere que la base sea un **registro** (no una etiqueta directa). Para acceder a una etiqueta de datos, usar el patrón de dos pasos:

```ensmes
cargar_direccion mi_tensor, r_puntero64
cargar_vector [r_puntero64], xmm0_128
```
---

### 39. guardar_vector (MOVUPS registro → memoria)

**Operando:** `guardar_vector xmm_origen, [registro_base + offset]`

**Descripción:** Guarda 4 floats (16 bytes) desde el registro vectorial origen hacia la dirección de memoria apuntada por el registro base. Fundamental para escribir resultados de operaciones SIMD de vuelta al heap.

**Opcode base:** `0F 11 /r` (MOVUPS r/m128, xmm)

**Ejemplo sin offset:** `guardar_vector xmm0_128, [r_puntero64]` -> 0F 11 06


**Ejemplo con offset:** `guardar_vector xmm1_128, [r_puntero64 + 16]` -> 0F 11 4E 10


**[Nota Técnica]:**
El campo `reg` del ModR/M contiene el registro XMM origen (no el destino, ya que la memoria "recibe"). Igual que `cargar_vector`, requiere registro base, no etiqueta directa.

---

### 40. sumar_vector (ADDPS)

**Operando:** `sumar_vector xmm_origen, xmm_destino`

**Descripción:** Suma 4 floats elemento a elemento en paralelo. Realiza `xmm_destino[i] = xmm_destino[i] + xmm_origen[i]` para i = 0, 1, 2, 3. Es la operación fundamental para sumar tensores en redes neuronales.

**Opcode base:** `0F 58 /r` (ADDPS xmm, xmm/m128)

**Ejemplo registro a registro:** `sumar_vector xmm1_128, xmm0_128` -> 0F 58 C1


**Ejemplo memoria a registro:** `sumar_vector [r_puntero64], xmm0_128` -> 0F 58 06

**[Nota Técnica]:**
Las operaciones aritméticas vectoriales **NO admiten operandos inmediatos**. No se puede hacer `sumar_vector xmm0_128, 5.0`. Para sumar una constante, primero hay que cargarla en un registro XMM desde memoria.

---

### 41. restar_vector (SUBPS)

**Operando:** `restar_vector xmm_origen, xmm_destino`

**Descripción:** Resta 4 floats elemento a elemento en paralelo. Realiza `xmm_destino[i] = xmm_destino[i] - xmm_origen[i]`.

**Opcode base:** `0F 5C /r` (SUBPS xmm, xmm/m128)

**Ejemplo:** `restar_vector xmm1_128, xmm0_128` -> 0F 5C C1

---

### 42. multiplicar_vector (MULPS)

**Operando:** `multiplicar_vector xmm_origen, xmm_destino`

**Descripción:** Multiplica 4 floats elemento a elemento en paralelo. Realiza `xmm_destino[i] = xmm_destino[i] * xmm_origen[i]`. Es la operación más usada en IA para multiplicar pesos por entradas.

**Opcode base:** `0F 59 /r` (MULPS xmm, xmm/m128)

**Ejemplo:** `multiplicar_vector xmm1_128, xmm0_128` -> 0F 59 C1

---

### 43. dividir_vector (DIVPS)

**Operando:** `dividir_vector xmm_origen, xmm_destino`

**Descripción:** Divide 4 floats elemento a elemento en paralelo. Realiza `xmm_destino[i] = xmm_destino[i] / xmm_origen[i]`.

**Opcode base:** `0F 5E /r` (DIVPS xmm, xmm/m128)

**Ejemplo:** `dividir_vector xmm1_128, xmm0_128` -> 0F 5E C1

**[Nota Técnica]:**
A diferencia de la división entera (`dividir`), que usa registros ocultos `RDX:RAX` y produce cociente y resto, la división vectorial es limpia y simétrica: solo opera registro contra registro sin efectos secundarios.

---

### 44. y_vector (ANDPS)

**Operando:** `y_vector xmm_origen, xmm_destino`

**Descripción:** Realiza AND bit a bit entre 4 floats empaquetados. Fundamental para aplicar **máscaras** en IA (ej. ReLU: poner a cero los valores negativos).

**Opcode base:** `0F 54 /r` (ANDPS xmm, xmm/m128)

**Ejemplo:** `y_vector xmm1_128, xmm0_128` -> 0F 54 C1

---

### 45. o_vector (ORPS)

**Operando:** `o_vector xmm_origen, xmm_destino`

**Descripción:** Realiza OR bit a bit entre 4 floats empaquetados. Útil para combinar máscaras lógicas.

**Opcode base:** `0F 56 /r` (ORPS xmm, xmm/m128)

**Ejemplo:** `o_vector xmm1_128, xmm0_128` -> 0F 56 C1

---

### 46. o_exclusivo_vector (XORPS)

**Operando:** `o_exclusivo_vector xmm_origen, xmm_destino`

**Descripción:** Realiza XOR bit a bit entre 4 floats empaquetados. Útil para invertir máscaras o poner a cero un registro rápidamente (`o_exclusivo_vector xmm0_128, xmm0_128` → xmm0 = 0).

**Opcode base:** `0F 57 /r` (XORPS xmm, xmm/m128)

**Ejemplo:** `o_exclusivo_vector xmm1_128, xmm0_128` -> 0F 57 C1

---

### 47. comparar_vectigu (CMPPS - Igual)

**Operando:** `comparar_vectigu xmm_origen, xmm_destino`

**Descripción:** Compara 4 floats elemento a elemento buscando igualdad. Genera una **máscara** en `xmm_destino`: cada float se convierte en `0xFFFFFFFF` si es igual, o `0x00000000` si no lo es. Esta máscara se puede aplicar luego con `y_vector` para filtrar valores.

**Opcode base:** `0F C2 /r ib` (CMPPS xmm, xmm/m128, imm8)
**Inmediato:** `0x00` (Equal)

**Ejemplo:** `comparar_vectigu xmm1_128, xmm0_128` -> 0F C2 C1 00

---

### 48. comparar_vectmen (CMPPS - Menor que)

**Operando:** `comparar_vectmen xmm_origen, xmm_destino`

**Descripción:** Compara si `xmm_destino[i] < xmm_origen[i]`. Genera máscara de `0xFFFFFFFF` donde la condición es verdadera. Ideal para detectar valores negativos en una red neuronal.

**Opcode base:** `0F C2 /r ib`
**Inmediato:** `0x01` (Less Than)

**Ejemplo:** `comparar_vectmen xmm1_128, xmm0_128` -> 0F C2 C1 01

---

### 49. comparar_vectormenigu (CMPPS - Menor o igual)

**Operando:** `comparar_vectormenigu xmm_origen, xmm_destino`

**Descripción:** Compara si `xmm_destino[i] <= xmm_origen[i]`. Genera máscara booleana vectorial.

**Opcode base:** `0F C2 /r ib`
**Inmediato:** `0x02` (Less than or Equal)

**Ejemplo:** `comparar_vectormenigu xmm1_128, xmm0_128` -> 0F C2 C1 02

---

### 50. comparar_vectordist (CMPPS - Distinto)

**Operando:** `comparar_vectordist xmm_origen, xmm_destino`

**Descripción:** Compara si `xmm_destino[i] != xmm_origen[i]`. Genera máscara donde los valores son diferentes.

**Opcode base:** `0F C2 /r ib`
**Inmediato:** `0x04` (Not Equal)

**Ejemplo:** `comparar_vectordist xmm1_128, xmm0_128` -> 0F C2 C1 04

**[Nota Técnica sobre Comparaciones Vectoriales]:**
A diferencia de `comparar` en enteros (que solo establece banderas de CPU), las comparaciones vectoriales **producen un resultado visible** en el registro destino: una máscara de bits completa (0xFFFFFFFF o 0x00000000 por cada float). Esto permite encadenar comparaciones con operaciones lógicas (`y_vector`, `o_vector`) para crear filtros complejos sin saltos de flujo, lo cual es crítico para el rendimiento en IA (evita branch misprediction).

---

## Directivas de Datos Vectoriales

### 51. definir_vectflot

**Sintaxis:** `definir_vectflot valor1, valor2, valor3, valor4`

**Descripción:** Define 4 floats de 32 bits (16 bytes totales) en la sección `.datos`. Los valores se escriben en formato IEEE 754 little-endian.

**Ejemplo:**
``` ensmes
mi_vector:
definir_vectflot 1.0, 2.0, 3.0, 4.0
```

**[Nota Técnica]:**
Los separadores pueden ser comas o espacios. Cada float ocupa exactamente 4 bytes. Para tensores de más de 4 elementos, repetir la directiva o usar múltiples líneas.

---

### 52. reservar_vectflot

**Sintaxis:** `reservar_vectflot cantidad`

**Descripción:** Reserva espacio para `cantidad` floats (4 bytes cada uno) en la sección `.datos`, inicializado a cero.

**Ejemplo:**

``` ensmes
resultado:
reservar_vectflot 4 # Reserva 16 bytes (4 floats)
```

---

### 53. mezclar_vector (SHUFPS)

**Operando:** `mezclar_vector xmm_origen, xmm_destino, patron_inmediato`

**Descripción:** Reordena los 4 floats empaquetados del registro destino según un patrón de 8 bits (2 bits por float). Permite duplicar, intercambiar o seleccionar floats específicos dentro del mismo registro o entre dos registros. Es fundamental para reducciones horizontales (sumar los 4 floats de un registro entre sí) y para reorganizar tensores antes de operaciones SIMD.

**Opcode base:** `0F C6 /r ib` (SHUFPS xmm, xmm/m128, imm8)

**Ejemplo de intercambio de pares:** `mezclar_vector xmm0_128, xmm0_128, 177` -> 0F C6 C0 B1

Resultado: si xmm0 = [1.0, 2.0, 3.0, 4.0], tras ejecutar queda [2.0, 1.0, 4.0, 3.0].

**Ejemplo de duplicación del primer float:** `mezclar_vector xmm0_128, xmm0_128, 0` -> 0F C6 C0 00

Resultado: xmm0 = [1.0, 1.0, 1.0, 1.0].

**[Nota Técnica sobre el patrón de 8 bits]:**
El byte inmediato se divide en 4 campos de 2 bits cada uno:
- Bits 0-1: qué float va a la posición 0 (00=origen[0], 01=origen[1], 10=origen[2], 11=origen[3])
- Bits 2-3: qué float va a la posición 1
- Bits 4-5: qué float va a la posición 2 (del registro origen)
- Bits 6-7: qué float va a la posición 3 (del registro origen)

**Patrón 177 (0xB1 = 10110001):**
- Posición 0 ← origen[1] (bits 01)
- Posición 1 ← origen[0] (bits 00)
- Posición 2 ← origen[3] (bits 11)
- Posición 3 ← origen[2] (bits 10)

**[Nota Técnica sobre Reducción Horizontal]:**
Para sumar los 4 floats de un registro XMM (necesario para producto punto), se usan dos `mezclar_vector` seguidos de `sumar_vector`:
xmm0 = [A, B, C, D]

```ensmes
mezclar_vector xmm0, xmm1, 0xB1 # xmm1 = [B, A, D, C]
sumar_vector xmm1, xmm0 # xmm0 = [A+B, A+B, C+D, C+D]
mezclar_vector xmm0, xmm2, 0x4E # xmm2 = [C+D, C+D, A+B, A+B+C+D]
sumar_vector xmm2, xmm0 # xmm0[0] = A+B+C+D ← producto punto escalar
```

---

### 54. vmultiplicar_vector (VMULPS)

**Operando:** `vmultiplicar_vector <destino_ymm>, <origen_ymm>`

**Descripción:** Multiplica elemento a elemento 8 floats de 
precisión simple (32 bits) contenidos en dos registros YMM de 
256 bits. El resultado se almacena en el registro destino. Es 
la operación fundamental de kernels de producto punto, capas 
densas y operaciones de atención en transformers.

**Opcode base:** `C4 E1 7C 59 /r` (VEX.256.NP VMULPS)

**Ejemplo:** `vmultiplicar_vector ymm0_256, ymm1_256` 
-> `C4 E1 7C 59 C1`

Resultado: si ymm0 = [2.0×8] y ymm1 = [3.0×8], tras ejecutar 
ymm0 queda [6.0×8].

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C → pp=00 (sin prefijo 66h), L=1 (256 bits)
- pp=00 selecciona la variante PS (packed single), NO PD.
- Un error aquí (usar 0x7D) causa interpretación como doubles, 
  generando resultados matemáticamente imposibles (bug histórico 
  resuelto en este proyecto).

**[Uso en IA]:** Base de todas las operaciones matriciales. 
Una multiplicación de matrices 8×8 se reduce a 64 vmulps + 
sumas acumuladas. Sin esta instrucción, el rendimiento en IA 
sería 8x inferior.

---

### 55. vcargar_vector (VMOVUPS)

**Operando:** `vcargar_vector [r_puntero64], ymm_destino`

**Descripción:** Carga 8 floats de precisión simple (32 bits) desde una dirección de memoria hacia un registro YMM de 256 bits. Es la operación fundamental para traer datos desde el heap, la pila o buffers de entrada hacia los registros vectoriales para su procesamiento.

**Opcode base:** `C4 E1 7C 10 /r` (VEX.256.NP VMOVUPS)

**Ejemplo:** `vcargar_vector [r_puntero64], ymm0_256` -> `C4 E1 7C 10 06` (si r_puntero64 es rsi)

Resultado: Los 32 bytes apuntados por `r_puntero64` se cargan en `ymm0_256`.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00 (sin prefijo 66h), L=1 (256 bits).
- Al ser una instrucción de movimiento puro, no requiere el prefijo 66h.

**[Uso en IA]:** Carga de tensores de entrada, pesos de redes neuronales y activaciones desde memoria principal hacia los registros SIMD.

---

### 56. vguardar_vector (VMOVUPS)

**Operando:** `vguardar_vector ymm_origen, [r_puntero64]`

**Descripción:** Guarda los 8 floats de precisión simple (32 bits) contenidos en un registro YMM de 256 bits hacia una dirección de memoria. Es la operación simétrica a `vcargar_vector` y es vital para persistir resultados o pasarlos a la siguiente capa de procesamiento.

**Opcode base:** `C4 E1 7C 11 /r` (VEX.256.NP VMOVUPS)

**Ejemplo:** `vguardar_vector ymm0_256, [r_puntero64]` -> `C4 E1 7C 11 06` (si r_puntero64 es rsi)

Resultado: Los 32 bytes de `ymm0_256` se escriben en la memoria apuntada por `r_puntero64`.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00, L=1.
- Requiere que la dirección de memoria esté alineada a 32 bytes para máximo rendimiento, aunque VMOVUPS permite desalineación (con penalización).

**[Uso en IA]:** Guardado de resultados de capas, escrituras en buffers de salida y persistencia de tensores intermedios.

---

### 57. vsumar_vector (VADDPS)

**Operando:** `vsumar_vector ymm_origen, ymm_destino`

**Descripción:** Suma elemento a elemento 8 floats de precisión simple contenidos en dos registros YMM de 256 bits. El resultado se almacena en el registro destino.

**Opcode base:** `C4 E1 7C 58 /r` (VEX.256.NP VADDPS)

**Ejemplo:** `vsumar_vector ymm1_256, ymm0_256` -> `C4 E1 7C 58 C1`

Resultado: si $ymm0 = [1.0 \times 8]$ y $ymm1 = [2.0 \times 8]$, tras ejecutar $ymm0$ queda $[3.0 \times 8]$.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00, L=1.
- pp=00 selecciona la variante PS (packed single).

**[Uso en IA]:** Adición de sesgos (bias) en capas densas, conexiones residuales (ResNet) y acumulación de gradientes.

---

### 58. vrestar_vector (VSUBPS)

**Operando:** `vrestar_vector ymm_origen, ymm_destino`

**Descripción:** Resta elemento a elemento 8 floats de precisión simple contenidos en dos registros YMM de 256 bits. El resultado se almacena en el registro destino.

**Opcode base:** `C4 E1 7C 5C /r` (VEX.256.NP VSUBPS)

**Ejemplo:** `vrestar_vector ymm1_256, ymm0_256` -> `C4 E1 7C 5C C1`

Resultado: si $ymm0 = [5.0 \times 8]$ y $ymm1 = [2.0 \times 8]$, tras ejecutar $ymm0$ queda $[3.0 \times 8]$.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00, L=1.

**[Uso en IA]:** Cálculo de errores (loss functions), gradientes, centrado de datos (restar la media) y operaciones de atención.

---

### 59. vdividir_vector (VDIVPS)

**Operando:** `vdividir_vector ymm_origen, ymm_destino`

**Descripción:** Divide elemento a elemento 8 floats de precisión simple contenidos en dos registros YMM de 256 bits. El resultado se almacena en el registro destino.

**Opcode base:** `C4 E1 7C 5E /r` (VEX.256.NP VDIVPS)

**Ejemplo:** `vdividir_vector ymm1_256, ymm0_256` -> `C4 E1 7C 5E C1`

Resultado: si $ymm0 = [8.0 \times 8]$ y $ymm1 = [2.0 \times 8]$, tras ejecutar $ymm0$ queda $[4.0 \times 8]$.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00, L=1.
- ⚠️ **Histórico:** Un error común es usar 0x7D (pp=01), lo que fuerza doble precisión (doble) y corrompe los resultados. Siempre 0x7C para floats de 32 bits.

**[Uso en IA]:** Normalización de vectores, operación de división en Softmax y escalado de gradientes.

---

### 60. replicar_escalar (VBROADCASTSS)

**Operando:** `replicar_escalar [r_puntero64], ymm_destino`

**Descripción:** Lee un único float de 32 bits desde la memoria y lo replica (broadcast) en los 8 lanes de un registro YMM de 256 bits. Es fundamental para convertir un escalar en un vector constante sin necesidad de cargar 8 valores desde memoria.

**Opcode base:** `C4 E1 7C 18 /r` (VEX.256.66.0F38.WIG VBROADCASTSS)

**Ejemplo:** `replicar_escalar [r_puntero64], ymm0_256` -> `C4 E1 7C 18 06`

Resultado: si en memoria hay $2.5$, tras ejecutar $ymm0$ queda $[2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5]$.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00, L=1. (Nota: VBROADCASTSS usa el mapa de opcodes 0F38, pero mantiene pp=00 para simple precisión).

**[Uso en IA]:** Cargar constantes (como el learning rate, épsilon para estabilidad numérica, o un bias escalar) y expandirlas para operar con vectores completos.

---

### 61. vfma_vector (VFMADD132PS)

**Operando:** `vfma_vector ymm_origen1, ymm_origen2, ymm_destino`

**Descripción:** Fused Multiply-Add (FMA). Multiplica los 8 floats de `ymm_origen1` por los 8 floats de `ymm_origen2`, suma el resultado a los 8 floats de `ymm_destino` y almacena el resultado final en `ymm_destino`. Todo esto en una sola instrucción y con un solo redondeo, lo que maximiza el rendimiento y la precisión.

**Opcode base:** `C4 E2 7D 98 /r` (VEX.256.66.0F38.WIG VFMADD132PS)

**Ejemplo:** `vfma_vector ymm1_256, ymm2_256, ymm0_256` -> `C4 E2 7D 98 C2`

Resultado: $ymm0 = (ymm1 \times ymm2) + ymm0$. Si $ymm1=[2.0]$, $ymm2=[3.0]$, $ymm0=[1.0]$, el resultado es $ymm0=[7.0]$.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 2 = 0xE2 -> mmmmm=00010 (mapa 0F38).
- Byte 3 = 0x7D -> pp=01 (66h), L=1. 
- ⚠️ **Nota crucial:** A diferencia de las operaciones aritméticas básicas (suma, resta, mul, div) que usan `pp=00` (0x7C), las instrucciones FMA **SÍ requieren** `pp=01` (0x7D) según la especificación de Intel. Esto es intencional y correcto.

**[Uso en IA]:** Es la instrucción más importante para Inteligencia Artificial. Es el núcleo de las multiplicaciones de matrices (matmul), capas densas (fully connected), convoluciones (CNN) y productos punto. Un CPU moderno puede ejecutar 2 FMA por ciclo por núcleo, duplicando el rendimiento teórico de IA.

---

### 62. vsqrt_vector (VSQRTPS)

**Operando:** `vsqrt_vector <origen_ymm>, <destino_ymm>`

**Descripción:** Calcula la raíz cuadrada elemento a elemento de 8 floats de precisión simple (32 bits) contenidos en un registro YMM de 256 bits. El resultado se almacena en el registro destino. Es la operación fundamental para normalización de vectores, cálculo de distancias euclídeas y funciones de activación en redes neuronales.

**Opcode base:** `C4 E1 7C 51 /r` (VEX.256.NP VSQRTPS)

**Ejemplo:** `vsqrt_vector ymm0_256, ymm1_256` -> `C4 E1 7C 51 C1`

Resultado: si $ymm0 = [4.0, 9.0, 16.0, 25.0, 36.0, 49.0, 64.0, 81.0]$, tras ejecutar $ymm1 = [2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0]$.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00 (sin prefijo 66h), L=1 (256 bits).
- vvvv = ~origen (fuente), reg = destino (segundo operando).
- VSQRTPS es una instrucción unaria: solo tiene una fuente (el origen) y un destino.

**[Uso en IA]:** Normalización L2 de vectores de embeddings, cálculo de distancias euclídeas en k-NN, funciones de activación como GELU, y operaciones de física en simulaciones.

---

### 63. vmin_vector (VMINPS)

**Operando:** `vmin_vector <origen_ymm>, <destino_ymm>`

**Descripción:** Calcula el mínimo elemento a elemento entre 8 floats de precisión simple contenidos en dos registros YMM de 256 bits. El resultado se almacena en el registro destino (segundo operando).

**Opcode base:** `C4 E1 7C 5D /r` (VEX.256.NP VMINPS)

**Ejemplo:** `vmin_vector ymm0_256, ymm1_256` -> `C4 E1 7C 5D C1`

Resultado: si $ymm0 = [5.0, -2.0, 3.0, 8.0, 1.0, 4.0, 7.0, 0.0]$ y $ymm1 = [2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0]$, tras ejecutar $ymm1 = [2.0, -2.0, 2.0, 2.0, 1.0, 2.0, 2.0, 0.0]$.

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00, L=1.
- vvvv = ~destino (que también es fuente1), reg = destino.
- ⚠️ **Convención:** El resultado se almacena en el SEGUNDO operando (destino).

**[Uso en IA]:** Clamping inferior de activaciones, implementación de funciones como LeakyReLU recortadas, y operaciones de reducción para encontrar mínimos en tensores.

---

### 64. vmax_vector (VMAXPS)

**Operando:** `vmax_vector <origen_ymm>, <destino_ymm>`

**Descripción:** Calcula el máximo elemento a elemento entre 8 floats de precisión simple contenidos en dos registros YMM de 256 bits. El resultado se almacena en el registro destino (segundo operando). Es la instrucción clave para implementar ReLU vectorizado en una sola operación.

**Opcode base:** `C4 E1 7C 5F /r` (VEX.256.NP VMAXPS)

**Ejemplo:** `vmax_vector ymm0_256, ymm1_256` -> `C4 E1 7C 5F C1`

Resultado: si $ymm0 = [-3.0, 2.0, -1.0, 5.0, -0.5, 4.0, -8.0, 1.0]$ y $ymm1 = [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0]$, tras ejecutar $ymm1 = [0.0, 2.0, 0.0, 5.0, 0.0, 4.0, 0.0, 1.0]$ (ReLU).

**[Nota Técnica sobre el prefijo VEX]:**
- Byte 3 = 0x7C -> pp=00, L=1.
- vvvv = ~destino (que también es fuente1), reg = destino.
- ⚠️ **Convención:** El resultado se almacena en el SEGUNDO operando (destino). Para ReLU: `vmax_vector activaciones, ceros` guarda el resultado en `ceros`.

**[Uso en IA]:** Implementación de ReLU (Rectified Linear Unit), la función de activación más usada en redes neuronales profundas. También para clamping superior y operaciones de saturación.

---

### 65. convert_flotent (CVTTPS2DQ)

**Operando:** `convert_flotent <origen_ymm>, <destino_ymm>`

**Descripción:** Convierte 8 floats de precisión simple (32 bits) a 8 enteros con signo de 32 bits, truncando hacia cero (descartando la parte fraccionaria). El resultado se almacena en el registro destino (segundo operando). Es el puente obligatorio entre el mundo float y el mundo int.

**Opcode base:** `C4 E1 7E 5B /r` (VEX.256.F3 CVTTPS2DQ)

**Ejemplo:** `convert_flotent ymm0_256, ymm1_256` -> `C4 E1 7E 5B C1`

Resultado: si $ymm0 = [3.7, -2.9, 0.0, 5.1, -1.5, 8.0, 2.3, -0.7]$, tras ejecutar $ymm1 = [3, -2, 0, 5, -1, 8, 2, 0]$.

**[Nota Técnica sobre el prefijo VEX]:**
- ⚠️ **CRÍTICO:** Byte 3 = **0x7E** -> pp=10 (prefijo F3h), L=1.
- ⚠️ **Trampa de precisión #2:** Las conversiones float->int se diferencian por prefijo, no por opcode (ambas usan opcode 5B):
  - **F3h (pp=10, byte 0x7E)** -> `CVTTPS2DQ` (truncamiento hacia cero) ✓
  - **66h (pp=01, byte 0x7D)** -> `CVTPS2DQ` (redondeo al más cercano) ✗
- Usar 0x7D en lugar de 0x7E genera redondeo en vez de truncamiento, produciendo resultados matemáticamente incorrectos.
- vvvv = ~origen (fuente), reg = destino.

**[Uso en IA]:** Cuantización de modelos (float32 -> int8/int32), indexado de arrays con resultados de cálculos float, hashing de valores float, y conversión de salidas de redes neuronales a índices discretos.

---

