# Pruebas y experimentos

Todo experimento: semilla fija, parámetros anotados, CSV en `data/experiments/`, máquina y sistema.

## Voz (3 hablantes voluntarios, con consentimiento)

Condiciones: silencio, conversación de fondo, ruido fuerte. 10 intenciones por hablante y condición, con formulaciones distintas.

Llenar una copia de `data/experiments/voice_trials_template.csv` (una fila por orden; `expected` = `unknown` en las que deben rechazarse) y calcular con `python3 tools/voice_report.py archivo.csv`: éxito por ruido y por hablante, rechazos, latencia mediana y matriz de confusión. La intención obtenida y la latencia salen de `data/transcripts/commands.csv` y de la nota `(voz)` del panel de órdenes. Solo con consentimiento ([PRIVACY.md](PRIVACY.md)).

| Hablante | Ruido | Orden dicha | Transcripción | Intención esperada | Obtenida | Latencia (ms) | Resultado |
|---|---|---|---|---|---|---|---|

Métricas: tasa de éxito de intención; tasa de comandos bien rechazados; latencia desde fin de habla hasta acción; matriz de confusión; desfase labial con y sin sincronización.

## Simulación

Reproducir: `python3 tools/run_experiments.py build` (semillas 1 a 5; promedios; la misma semilla da el mismo archivo). Datos completos en `data/experiments/summary.csv`. Medido el 2026-11-27 con medidas estimadas, así que **hay que repetirlo con las reales**.

| Escenario | Agentes | Evacuados | Último en salir (s) | Distancia media (m) | Congestión (agente-s) | Colisiones |
|---|---|---|---|---|---|---|
| alarma | 40 | 40 | 38.8 | 18.4 | 443 | 29 |
| alarma | 80 | 80 | 75.4 | 22.5 | 2188 | 207 |
| incendio | 40 | 36 | 57.3 | 23.9 | 1555 | 17 |
| incendio | 80 | 72 | 89.1 | 27.5 | 4823 | 194 |
| sismo | 40 | 30.4 | 42.0 | 15.0 | 3317 | 19 |
| sismo | 80 | 72 | 76.9 | 22.8 | 4546 | 174 |
| congestión | 80 | 80 | 71.2 | 22.8 | 2289 | 252 |

Quien no sale queda esperando porque la emergencia le cortó el paso. El carro está junto a la escalera central (el punto más transitado según las rutas registradas) y aun así su efecto es pequeño: sube las colisiones de 207 a 252, pero el último sale antes que en la alarma.

A* contra Dijkstra, desde los 10 ambientes (`planners.csv`): rutas de igual longitud; A* examina en promedio 32 nodos y Dijkstra 65. El tiempo por consulta es de unos microsegundos y con este grafo casi no se distingue.

Comparar rutas y A* contra Dijkstra.

### Ruta corta contra ruta según riesgo

Incendio en cuatro puntos del pasillo, 5 semillas (`data/experiments/routing.csv`). En todos los casos salen las mismas personas.

| Foco | Agentes | Último en salir, corta / riesgo (s) | Colisiones, corta / riesgo |
|---|---|---|---|
| oeste | 40 | 46.9 / 46.9 | 30 / 27 |
| oeste | 80 | 83.2 / 84.5 | 243 / 230 |
| central | 40 | 57.3 / 57.3 | 17 / 17 |
| central | 80 | 88.9 / 87.8 | 198 / 196 |
| medio | 40 | 44.7 / 48.2 | 16 / 16 |
| medio | 80 | 66.7 / 73.2 | 166 / 157 |
| este | 40 | 64.4 / 64.4 | 29 / 23 |
| este | 80 | 101.7 / 90.4 | 256 / 201 |

No mejora de forma general: ayuda claramente con el foco al este y 80 personas, empeora el tiempo con el foco en medio. Posible razón: es un pasillo único y la única alternativa es otra escalera. El humo total lo dominan los atrapados; por eso el CSV trae también `smoke_out_s` (solo quienes salen).

## Rendimiento

| Máquina | Agentes | FPS medio | Tiempo de cuadro (ms) |
|---|---|---|---|
| Core Ultra 9 285H, gráficos Intel (ARL), Fedora 45, 1280x720 con escala, Release, cámara libre | 40 | 472 | 2.1 |
| la misma | 100 | 439 | 2.3 |
| la misma | 200 | 365 | 2.7 |

600 cuadros sin vsync, 2026-11-27, sin emergencia. Medido antes de los efectos.

Con la interfaz nueva y los efectos (400 cuadros, 2026-11-27 por la noche, con otros programas abiertos):

| Agentes | Con efectos, FPS (ms) | Sin efectos (`--no-effects`), FPS (ms) |
|---|---|---|
| 40 | 168 (5.9) | 249 (4.0) |
| 100 | 156 (6.4) | 235 (4.3) |
| 200 | 128 (7.8) | 216 (4.6) |

## Órdenes de la defensa (enunciado 9.4)

1. Dirígete al laboratorio, verifica si la salida está bloqueada y busca una ruta alternativa.
2. Simula un incendio cerca de la escalera y dime cuántos agentes no pueden evacuar.
3. Acompaña al avatar más alejado de la salida y explica por qué elegiste esa ruta.
4. Apaga las luces principales, activa las de emergencia y compara la visibilidad.
5. Detente, cancela la orden anterior y dime tu posición actual.

## Ensayo de la prueba integradora

- [pendiente] Emergencia en lugar no anunciado
- [pendiente] Obstáculo modificado en vivo
- [pendiente] Orden por voz: transcripción, validación, acción, respuesta hablada con labios, rutas y métricas
- [pendiente] Con el servicio de voz o IA desconectado, la simulación sigue
- [pendiente] Cambiar cámara y explicar la matemática
- [pendiente] Orden ambigua o peligrosa rechazada
