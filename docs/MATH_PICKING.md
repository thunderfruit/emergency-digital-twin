# Matemática del pipeline y del picking

Código: `src/render/Pipeline.h`, `src/physics/Picking.cpp`. Pruebas: `tests/test_picking.cpp`.

## De ida

| Etapa | Cálculo |
|---|---|
| mundo | `M · (local, 1)` |
| vista | `V · mundo` |
| clip | `P · vista` |
| NDC | `clip.xyz / clip.w` |
| ventana | `x = (ndc.x + 1)/2 · ancho`, `y = (ndc.y + 1)/2 · alto`, `z = (ndc.z + 1)/2` |

Dentro del volumen de recorte si `w > 0` y `-w ≤ x, y, z ≤ w`.

La ventana de OpenGL tiene el origen **abajo** a la izquierda; el ratón, **arriba**. Por eso `y_OpenGL = alto - y_ratón`. Con la pantalla escalada, además, los píxeles del ratón se multiplican por `framebuffer / ventana`.

## De vuelta (picking)

1. `ndc.x = 2·px/ancho - 1`, `ndc.y = 1 - 2·py/alto`
2. Dos puntos: `(ndc.x, ndc.y, -1, 1)` (plano near) y `(ndc.x, ndc.y, 1, 1)` (plano far).
3. Multiplicar cada uno por `inversa(P·V)` y **dividir entre su w**.
4. Rayo: origen en el primero, dirección hacia el segundo.

Funciona igual en perspectiva (rayos que divergen) y ortográfica (rayos paralelos).

## Rayo contra triángulo (Möller-Trumbore)

`O + t·D = (1-u-v)·A + u·B + v·C`. Se resuelve con productos cruz; hay impacto si `u ≥ 0`, `v ≥ 0`, `u + v ≤ 1` y `t ≥ 0`. Determinante casi cero: rayo paralelo. Gana el `t` menor.

Los triángulos se pasan a mundo con `M`; las coordenadas locales del punto salen con `inversa(M)`.

## Para practicar (cálculo manual)

fov 90°, aspecto 1, V identidad, punto (1, 0, -2), ventana 600 x 600.
`w_clip = 2`, `ndc = (0.5, 0, …)`, ventana = (450, 300).

## Limitaciones

Se prueban todos los triángulos de todas las cajas (no usa la rejilla espacial). A los agentes se los elige por su caja envolvente, no por la malla del cuerpo. El clic elige un punto de la superficie y el vértice de ese triángulo más cercano a él.
