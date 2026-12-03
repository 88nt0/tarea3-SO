# Simulador de asignación de archivos en disco

Tarea 3 de Sistemas Operativos (UDP). Simula un disco dividido en bloques y la asignación de archivos con tres mecanismos: contigua, enlazada e indexada. Cada 2 segundos se crea un archivo de tamaño aleatorio, y desde los 30 segundos se elimina un archivo y se simula un acceso lógico cada 5 segundos. Cuando no se puede almacenar un archivo, la simulación termina y muestra las estadísticas. Está hecho en C++17.

## Requisitos

- Linux (probado en Ubuntu)
- g++ con soporte C++17
- make

```bash
sudo apt install build-essential
```

## Cómo compilar

```bash
git clone https://github.com/88nt0/tarea3-so.git
cd tarea3-so
make
```

`make` ejecuta `g++ -Wall -Wextra -std=c++17 simulador.cpp -o simulador -lpthread` y genera el ejecutable `simulador`. No entrega warnings.

## Cómo ejecutar

```bash
./simulador disco_MB bloque_KB mecanismo min_KB max_KB [velocidad] [semilla]
```

| Parámetro | Qué es |
|---|---|
| `disco_MB` | tamaño del disco en MB (entero >= 1) |
| `bloque_KB` | tamaño de cada bloque en KB (entero >= 1, no puede superar el disco) |
| `mecanismo` | `contigua`, `enlazada` o `indexada` |
| `min_KB`, `max_KB` | rango de tamaños de los archivos en KB (`max_KB >= min_KB`) |
| `velocidad` | opcional, entero de 1 a 1000 que acelera el tiempo (por defecto 1, tiempo real) |
| `semilla` | opcional, semilla aleatoria para repetir una simulación |

Ejemplos:

```bash
./simulador 20 4 contigua 100 500
./simulador 20 4 enlazada 100 500
./simulador 20 4 indexada 100 500
./simulador 20 4 indexada 100 500 50 7
```

El último ejemplo corre 50 veces más rápido y con la semilla 7. Con parámetros inválidos el programa muestra el error o el uso y termina con código 1. Con `Ctrl + C` se detiene la simulación y se muestran las estadísticas.

## Qué muestra el programa

Cada segundo imprime `[t=Ns]` y, según corresponda:

- `[CREAR]`: archivo creado, su tamaño y los bloques que ocupa (agrupados en rangos, por ejemplo `0-41,60-80`). En la indexada también muestra los bloques índice.
- `[ELIMINAR]`: archivo eliminado y los bloques que se liberan.
- `[ACCESO]`: posición lógica pedida (en bytes), bloque lógico, bloque físico donde está y cantidad de accesos que costó encontrarlo.
- `Fragmentacion externa`: porcentaje, cantidad de huecos libres y tamaño del hueco mayor.
- `[FIN]`: motivo del término (espacio insuficiente o fragmentación externa).

Al terminar se imprimen las estadísticas: utilización del disco, archivos creados y eliminados, fragmentación externa y promedio de accesos para localizar bloques.

## Cómo funciona

El disco es un arreglo con un dueño por bloque (`-1` si está libre, o el id del archivo). Cada archivo guarda la lista de bloques que usa, por lo que siempre se sabe qué bloques tiene y dónde están. El tamaño de cada archivo se sortea entre `min_KB` y `max_KB`. Los punteros miden 4 bytes.

**Contigua.** El archivo ocupa `ceil(tamaño / bloque)` bloques seguidos, buscados con primer ajuste (el primer hueco que alcance). Para acceder a una posición se calcula `inicio + posición / bloque`, por lo que cuesta 1 acceso. Si hay bloques libres suficientes pero ningún hueco contiguo, la simulación termina por fragmentación externa.

**Enlazada.** Cada bloque guarda 4 bytes para el puntero al siguiente, por lo que su espacio útil es `bloque - 4`. El archivo usa `ceil(tamaño / (bloque - 4))` bloques, tomados desde los primeros libres, aunque estén separados. Para llegar al bloque lógico k hay que recorrer la cadena desde el primero, por lo que cuesta `k + 1` accesos.

**Indexada.** Cada archivo tiene bloques índice con `bloque / 4` punteros cada uno, más sus bloques de datos. Si un índice no alcanza, se encadenan más bloques índice. El acceso cuesta `j + 1` lecturas de índice (con `j = k / punteros_por_índice`) más 1 de datos, que con un solo bloque índice son 2 accesos.

**Eventos periódicos.** Una sola línea de tiempo simulada: cada 2 segundos se crea un archivo, y desde el segundo 30, cada 5 segundos, se elimina un archivo al azar y se hace un acceso a un archivo y una posición al azar. El parámetro `velocidad` solo acorta la espera real entre segundos.

**Fragmentación externa.** Se calcula como `1 - hueco_mayor / bloques_libres`, expresado en porcentaje. Vale 0% si todo el espacio libre está junto y se acerca a 100% mientras más separado esté.

**Término.** La simulación termina si un archivo nuevo no cabe, porque no hay bloques libres suficientes o porque en la asignación contigua no existe un hueco seguido del tamaño necesario.

## Archivos

- `simulador.cpp`: todo el código del simulador
- `Makefile`: compilación

## Autor

Renato Sandoval
