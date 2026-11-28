# Órdenes al avatar

Código: `src/ai/`. Pruebas: `tests/test_orders.cpp`, que incluye las cinco órdenes del punto 9.4.

## Flujo

texto -> `KeywordModel` (intenciones) -> `CommandRegistry` (lista cerrada) -> comando (comprueba precondiciones) -> motor -> respuesta con datos del motor.

La voz entrará por la misma función (`CommandProcessor::process`). El texto nunca se ejecuta como código.

## Qué decir

| Intención | Ejemplo |
|---|---|
| move | ve al aula 305 |
| stop | detente |
| follow | sigue al agente 5; acompaña al más alejado |
| inspect | verifica si la salida está bloqueada |
| locate | dónde está el agente 5; dime tu posición |
| evacuate | evacúen el piso |
| block_route | bloquea la salida; desbloquea el aula 302 |
| toggle_lights | apaga las luces principales; activa las de emergencia |
| status | dime el estado; compara la visibilidad |
| compare_routes | compara las rutas desde el aula 302 |
| start_scenario | simula un incendio cerca de la escalera; simula un sismo |
| explain | explica por qué elegiste esa ruta |

Lugares: aulas 301, 302, 304, 305 y 306; oficinas de economía, contabilidad, administración e infraestructura; comisión de fiscalización; escalera oeste, central (o del medio) y este. "La escalera", "la salida", "el aula" o "el laboratorio" (provisional: no hay uno en el plano) van al más cercano y lo dice.

## Registro

Cada orden se agrega a `data/transcripts/commands.csv` (fuera de git): texto, intención, parámetros, resultado, respuesta y milisegundos.

## Limitaciones

- Frases fijas; sin contexto entre órdenes, salvo la explicación de la última ruta.
- "Cancela la orden anterior" detiene al avatar; no restaura lo que ya cambió.
- "Compara la visibilidad" cuenta las luces actuales; no mide iluminancia ni compara antes y después.
- Seguir a alguien lleva hasta sus waypoints, no pisa sus talones.
- El avatar dentro de un incendio no sufre daño: solo camina más lento.
