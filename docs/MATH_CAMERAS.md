# Matemática de las cámaras

Código: `src/render/Cameras.cpp`. Pruebas con valores comprobables: `tests/test_cameras.cpp`.

## Cadena

`p_clip = P · V · M · p_local`, `p_ndc = p_clip / w_clip`.

## Dirección a partir de dos ángulos

Con yaw = pitch = 0 se mira hacia -Z:

`f = (cos(pitch)·sin(yaw), sin(pitch), -cos(pitch)·cos(yaw))`

## Vista (lookAt)

Con el ojo `e`, el objetivo `t` y arriba `u`: `f = normalizar(t - e)`, `r = normalizar(f × u)`, `u' = r × f`. Las filas de la rotación son `r`, `u'`, `-f` y la traslación es `(-r·e, -u'·e, f·e)`.

El pitch se limita a ±1.55 rad: si `f` fuera paralelo a `u`, `f × u = 0` y la matriz se degenera. La cámara cenital mira justo hacia abajo, por eso usa `u = (0, 0, -1)`.

| Cámara | Ojo | Objetivo |
|---|---|---|
| libre | su posición | posición + f |
| orbital, seguimiento, inspección | t - f·distancia | punto fijo, agente seguido, objeto |
| cenital | t + (0, altura, 0) | t |

## Proyección

Perspectiva: campo vertical de 60°, `near` 0.1 (0.01 en inspección), `far` 200. `w_clip = -z_vista`, por eso lo lejano se ve más pequeño.

Ortográfica: `w_clip = 1`, el tamaño no depende de la profundidad. Su semialtura es `h = d·tan(fov/2)`, con `d` la distancia de enfoque: así lo que está a distancia `d` se ve igual al cambiar de proyección.

## Para practicar

Cámara libre en (0, 1.6, 5) sin girar. ¿Dónde queda el punto (0, 1.6, 3) en vista? Respuesta: (0, 0, -2).
