# Efectos: sombras, normales, transparencia, fuego y SSAO

Código: `src/render/Effects.cpp`, `shaders/basic.frag`, `ssao.frag`, `particle.vert`. Cada efecto se activa y desactiva en el Inspector, sección Efectos (o todos con `--no-effects`). En la defensa: mostrar con y sin, y explicar por qué cambia.

## Orden de cada cuadro

1. Profundidad vista desde el sol (mapa de sombras).
2. Cielo; luego edificio y avatares, lo sólido.
3. Vidrios, de atrás hacia delante; luego humo y fuego.
4. Oclusión ambiental a partir de la profundidad y composición en pantalla.
5. Líneas de depuración e interfaz.

## Sombras (shadow mapping)

El sol es direccional, así que su «cámara» es ortográfica y cubre la esfera que envuelve el edificio. Primero se guarda la profundidad vista desde él (4096 x 4096). Al iluminar, el punto se lleva con `P_sol · V_sol` a ese mapa: si está más lejos que lo guardado, algo lo tapa y no recibe sol.

- **Acné:** una superficie se sombrea a sí misma por la resolución finita. Se resta un sesgo `max(0.0015·(1 - N·L), 0.0004)`, mayor cuando la luz es rasante.
- **PCF:** se promedian 3 x 3 comparaciones (no profundidades) para suavizar el borde.
- Solo el sol proyecta sombra; las lámparas atraviesan paredes. Sin sol no hay mapa.

## Normal mapping

La textura `_n` guarda una normal por píxel en el espacio de la cara. Base TBN: T y B son las direcciones del mundo en que crecen u y v (la matriz de modelo aplicada a las mismas direcciones con las que se calculan las coordenadas de textura) y N la normal. `N' = normalizar([T B N] · (2·texel - 1))`. La geometría no cambia: solo la iluminación.

Los mapas salen del brillo de cada textura tomado como altura (las juntas son más oscuras): `n = normalizar(-dh/dx, -dh/dy, 1)`. Es una aproximación, no una medición del relieve. Como las texturas se repiten en espejo, en las repeticiones espejadas se invierte la pendiente.

## Transparencia

Las ventanas altas de las aulas son un hueco real con un vidrio: `color = alfa·vidrio + (1 - alfa)·fondo`. Esa mezcla no es conmutativa, por eso se dibujan **después de lo sólido, de la más lejana a la más cercana y sin escribir profundidad**. El orden es por objeto; con superficies que se cruzan no bastaría.

## Fuego y humo

Partículas sin memoria: el sombreador de vértices calcula la partícula `i` a partir de su número y del tiempo (no hay datos de vértices). Cada una es un cuadrado que mira siempre a la cámara (se suman las esquinas en espacio de vista). Los dos usan mezcla normal: con mezcla aditiva las llamas superpuestas se quemaban a blanco. Las partículas pegadas a la cámara se desvanecen. El tamaño del humo sigue el radio del escenario. Es una representación visual, **no una simulación de fluidos**.

## SSAO

Para cada píxel se reconstruye la posición en espacio de vista desde la profundidad (`inversa(P)`), y la normal con los píxeles vecinos. Se toman 16 muestras en la semiesfera sobre esa normal (radio 0.45 m); cada una se proyecta, se lee qué hay ahí y se mide **cuánto sobresale del plano de la superficie** (`dot(v, N)`). Lo que está en el mismo plano no tapa, por inclinado que se vea. La fracción tapada oscurece el píxel, sobre todo en rincones.

- Se calcula a media resolución, con una rotación distinta por píxel de un bloque 4 x 4, y luego un desenfoque 4 x 4 quita el patrón.
- Los píxeles se leen por índices enteros (`texelFetch`). Dos errores que dieron rayas: coordenadas decimales (el redondeo repetía un patrón) y comparar profundidades en vez de la altura sobre el plano (las paredes vistas de lado se sombreaban solas).
- Limitaciones: solo conoce lo que se ve en pantalla, y oscurece también la luz directa (lo físico sería solo la ambiental).

## Techos

Las cinco aulas tienen techo y una luz propia. Cuando el ojo está por encima de 3.2 m (cenital, orbital) se retiran para ver el interior; se pueden quitar siempre desde el Inspector.
