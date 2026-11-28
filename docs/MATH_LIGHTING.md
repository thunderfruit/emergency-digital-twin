# Matemática de la iluminación

Código: `shaders/basic.frag`, `src/scene/Light.h`. Todo se calcula en coordenadas de mundo.

## Blinn-Phong

`color = ambiente·k + Σ fuerza · color_luz · (difusa·k + especular·ks)`

- `N`: normal; `L`: hacia la luz; `V`: hacia el ojo (vectores unitarios).
- difusa = `max(N·L, 0)`
- `H = normalizar(L + V)`; especular = `max(N·H, 0)^32`, solo si la cara recibe luz.
- Ambiente según el sol: 0.42 de día (cielo nublado) y 0.08 sin él; en el apagón todavía se distinguen las formas.
- `k` es el color del objeto multiplicado por su textura.

Phong usa `(R·V)` con `R` el reflejo de `L`; Blinn-Phong usa el vector medio `H`, más barato y sin el corte brusco del brillo en ángulos rasantes.

## Tipos de luz

| Tipo | L | fuerza |
|---|---|---|
| direccional | `-dirección` | 1 |
| puntual | hacia su posición | atenuación |
| focal | hacia su posición | atenuación x cono |

Atenuación: `1 / (c + l·d + q·d²)` con c = 1, l = 0.09, q = 0.032.

Cono: `θ = (-L)·dirección`, `I = limitar((θ - cos(exterior)) / (cos(interior) - cos(exterior)), 0, 1)` con 25° y 40°. Se comparan cosenos: a mayor ángulo, menor coseno.

## Matriz normal

`N' = transpuesta(inversa(M3x3)) · N`. Con escala no uniforme (las cajas la usan), multiplicar por `M` dejaría la normal sin ser perpendicular.

## Proyección ortográfica

Los rayos de vista son paralelos, así que `V` es la misma para todos los puntos. Por eso `eye.w = 0` envía una dirección y no una posición.

## Limitaciones

Solo el sol proyecta sombras ([MATH_EFFECTS.md](MATH_EFFECTS.md)); las lámparas atraviesan las paredes. Máximo 24 luces. Sin corrección gamma.

## Para practicar

Una luz puntual a 5 m: ¿cuánto se atenúa? `1 / (1 + 0.45 + 0.8) = 0.44`.
