# Rutas de evacuación

Código: `src/navigation/`, grafo en `src/scene/Floor3.cpp`. Pruebas: `tests/test_navigation.cpp`.

## Grafo

Waypoints colocados a mano: a lo largo del pasillo, en cada puerta y dentro de cada ambiente. El costo de una arista es su longitud en metros. Una arista bloqueada no se usa. La prueba comprueba que ninguna atraviesa paredes ni muebles.

## Dijkstra y A*

Ambos sacan primero el nodo de menor prioridad.

- Dijkstra: prioridad = `g` (costo recorrido).
- A*: prioridad = `g + h`, con `h` = distancia en línea recta a la salida.

`h` nunca exagera lo que falta (es admisible y consistente), así que A* da una ruta igual de corta examinando los mismos nodos o menos.

## Recálculo

Se calcula la ruta a cada escalera y se toma la más corta. Al bloquear un paso se vuelve a planificar. El panel muestra **SIN RUTA** solo si el punto de partida no llega a ninguna de las tres.

## Rutas según riesgo (contribución original)

Con la casilla «ruta según riesgo» (o `--riesgo`), cada paso cuesta `longitud · (1 + riesgo)`. Cada 2 s:

- humo: `3 · max(0, 1 - d/radio)`, con `d` la distancia del centro del humo al paso;
- gente: `1 · personas a menos de 1.5 m / max(longitud, 1 m)`.

Solo se replanifica si algún paso cambia en más de 0.5, y un agente cambia de ruta solo si la nueva cuesta menos del 80 % de la suya, para que no oscile. Las constantes se fijaron antes de medir. Resultados en [TESTING.md](TESTING.md).

## Tiempo estimado

`distancia / 1.2 m/s`. No considera congestión ni la escalera.

## Limitaciones

Medidas estimadas. La ruta del panel es la de un solo punto de partida; la simulación está en [SIMULATION.md](SIMULATION.md). Muebles simplificados. Los waypoints no se generan solos.
