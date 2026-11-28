# Simulación

Código: `src/simulation/`, `src/physics/Collision.cpp`, `src/metrics/`. Pruebas: `tests/test_simulation.cpp`.

## Paso fijo

La simulación avanza de 1/60 s en 1/60 s, aparte del render. Con la misma semilla y el mismo binario se repite exactamente; entre compiladores o sistemas distintos puede variar ligeramente.

## Agentes

Radio 0.25 m. Velocidad de 1.0 a 1.4 m/s; uno de cada diez tiene movilidad reducida (0.6 m/s, 0.9 si lo auxilian). Aceleración máxima 2.5 m/s², velocidad máxima 1.5 m/s. Reaccionan a la alarma entre 1 y 5 s.

| Estado | Qué hace | Sale a |
|---|---|---|
| explorar | camina a ambientes al azar | advertir o evacuar, con la alarma |
| advertir (1 de cada 8) | 3 s quieto; quienes están a menos de 8 m reaccionan ya | evacuar |
| evacuar | sigue A* hasta la escalera más cercana con paso abierto; recalcula si cambia el grafo | esperar o auxiliar |
| auxiliar | acompaña a alguien con movilidad reducida | evacuar |
| esperar | no hay ruta; se queda hasta que se libere | evacuar |
| manual (tecla B) | se mueve con las flechas; chocan igual; no cuenta como evacuado | explorar |

Evitación: frena si hay gente cerca, se aparta y tiende a la derecha. Los cuerpos no se solapan.

## Colisiones y estructura espacial

Paredes y muebles son rectángulos alineados a los ejes. Una rejilla de 2 m guarda qué rectángulos toca cada celda: cada agente revisa solo su vecindad en lugar de los más de cien obstáculos en cada paso. Entre agentes se revisan todos los pares, suficiente hasta unos cientos.

## Escenarios

| Escenario | Parámetros | Modelo |
|---|---|---|
| alarma | agentes, semilla | evacuación sin daños; sirve de referencia |
| incendio | además, el origen (último clic) | humo que crece 0.25 m/s hasta 14 m; cierra desde el inicio los pasos a menos de 3 m del origen; apagón a los 5 s; dentro del humo se camina al 60 % |
| sismo | agentes, semilla | 6 s sin moverse; apagón; dos pasos al azar quedan bloqueados |
| congestión | agentes (probar 80 o más), semilla | un carro de 0.8 m cruza el pasillo junto a la escalera central, el punto más transitado |

## Simplificaciones declaradas

No es un modelo de fuego ni de sismo: no hay calor, toxicidad, daños estructurales ni pánico. El humo es un tinte, una niebla y partículas (solo visuales). Las escaleras no se simulan: llegar a su borde cuenta como evacuado. El carro empuja a las personas pero no cambia las rutas. Las medidas son estimadas. **No sirve como certificación de seguridad.**

## Correr

Casilla «Pueden correr» (activada en la aplicación; en `twin_experiment`, `--correr`, apagado por defecto). Corren quienes evacúan por sus propios medios, a 2.3 veces su velocidad (tope 3.2 m/s); no corren quienes tienen movilidad reducida, quien ayuda ni quien advierte. En control manual, Mayús. **Las tablas de TESTING.md son caminando.** El modelo no representa caídas ni empujones por correr, así que no sirve para argumentar que correr es seguro.

## Emergencias simultáneas

Con una emergencia en curso, otra se suma (por ejemplo alarma y luego incendio): se conservan las personas y el reloj, y cada una cuenta sus tiempos desde que empezó. Repetir la misma no hace nada. **0** reinicia; cuando todos salieron, la siguiente empieza de cero. Las órdenes habladas («simula un incendio») sí reinician.

## Rutas según riesgo

Casilla «ruta según riesgo» del panel (vale desde el siguiente escenario) o `twin_experiment ... --riesgo`. Fórmula en [MATH_NAVIGATION.md](MATH_NAVIGATION.md).

## Puertas

Al bloquear el paso de un aula se cierra su puerta; es solo visual, el bloqueo lo hace el grafo.

## Métricas (CSV)

`..._agents.csv`: ambiente de partida, estado final, movilidad reducida, evacuado, tiempo, distancia, segundos en congestión (3 o más personas a menos de 1.5 m), colisiones, segundos en humo, escalera de salida y ruta recorrida (puntos de paso). `..._events.csv`: emergencia, apagón y pasos bloqueados con su hora.

## Para practicar

¿Por qué en el incendio quedan personas esperando? Porque el origen corta el acceso a la puerta donde están: para ellas A* no encuentra ruta a ninguna escalera.
