# Matemática de gizmos y visualización

Código: `src/ui/Gizmo.cpp`, `src/render/DebugGeometry.cpp`. Pruebas: `tests/test_tools.cpp`.

## Matriz de modelo

`M = T · R · S`: primero escala, luego rota (cuaternión), al final traslada. El orden importa.

## Mover y escalar sobre un eje

Eje `P(s) = c + s·a` y rayo del ratón `O + t·D` (a y D unitarios). El `s` más cercano, con `b = a·D` y `r = c - O`:

`s = (b·(D·r) - a·r) / (1 - b²)`

- Mover: `posición = inicial + a·(s_actual - s_inicial)`.
- Escalar: `escala_i = inicial_i · s_actual / s_inicial`, mínimo 0.05. Usa los ejes propios del objeto para no deformarlo en cizalla.
- Si se mira a lo largo del eje, `1 - b² ≈ 0` y no hay solución: no se mueve.

## Rotar

Se corta el rayo con el plano de normal `n` (el eje) que pasa por el centro. Con los vectores inicial `u` y actual `v`:

`ángulo = atan2((u × v)·n, u·v)`, `q = giro(ángulo, n) · q_inicial`

## Elegir un eje

Se proyecta cada manija a pantalla y se toma la que pase a menos de 12 píxeles del cursor.

## Normales y tangentes

Normal: `transpuesta(inversa(M3x3)) · n`. Tangente: `M3x3 · t` (está sobre la superficie). Así siguen perpendiculares con escala no uniforme.

## Frustum

Esquinas: las 8 esquinas del cubo NDC (±1) multiplicadas por `inversa(P·V)` y divididas entre `w`.

Planos (Gribb-Hartmann): con las filas `f0..f3` de `P·V`, los planos son `f3 ± f0` (izq, der), `f3 ± f1` (abajo, arriba), `f3 ± f2` (near, far). Dentro: `n·p + d ≥ 0`.

## Recorte

Caja: si las 8 esquinas quedan fuera de un mismo plano, está fuera; si todas están dentro de todos, dentro; si no, cruza (criterio conservador).

Triángulo (Sutherland-Hodgman): se recorta contra los seis planos en espacio de recorte; al cruzar, `t = d0 / (d0 - d1)`. Un triángulo puede salir con más de tres vértices.

## Para practicar

Eje X por el origen, rayo vertical hacia abajo desde (3, 10, 0.5). ¿Cuánto vale `s`? Respuesta: 3.
