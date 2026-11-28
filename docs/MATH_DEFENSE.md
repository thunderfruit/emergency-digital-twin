# Cálculos a mano para la defensa

Cada número lo comprueba `tests/test_defense.cpp` con las funciones del programa. Practicarlos en papel sin mirar y luego cambiar un dato (fov, escala, ángulo) y recalcular: es lo que suele pedirse en vivo.

## 1. Local a mundo

Caja en (2, 0, -3), girada 90° sobre Y, escala (2, 1, 1). Vértice local (0.5, 0.5, 0.5).

`M = T·R·S`: escalar (1, 0.5, 0.5); girar 90° sobre Y, que hace `(x, y, z) -> (z, y, -x)`: (0.5, 0.5, -1); trasladar: **(2.5, 0.5, -4)**.

## 2. Mundo a vista

Cámara en (0, 1.6, 5) mirando hacia -Z, así que V solo traslada: `mundo - ojo` = **(2.5, -1.1, -9)**.

## 3. Proyección, recorte y ventana

fov 60°, aspecto 16/9, near 0.1, far 200. `f = 1/tan(30°) = 1.7321`.

- `x_clip = f/aspecto · x = 0.9743 · 2.5 = 2.4357`
- `y_clip = f · y = 1.7321 · (-1.1) = -1.9053`
- `z_clip = -(far+near)/(far-near) · z - 2·far·near/(far-near) = 1.001·9 - 0.2001 = 8.8089`
- `w_clip = -z = 9`

Dentro del volumen porque `-w ≤ x, y, z ≤ w`. NDC = clip/w = **(0.2706, -0.2117, 0.9788)**. En 1280 x 720: `x = (ndc.x+1)/2·1280` = **813.2**, `y` = **283.8** (desde abajo).

## 4. Píxel a rayo

El mismo píxel contado desde arriba: (813.2, 436.2). Deshacer con la inversa de `P·V` en near y far, dividir entre w y restar. La dirección es la del punto en vista, normalizada: `(2.5, -1.1, -9)/9.405` = **(0.2658, -0.1170, -0.9569)**.

## 5. Rayo contra triángulo

A (0,0,-5), B (1,0,-5), C (0,1,-5); rayo desde (0.25, 0.25, 0) hacia -Z. Möller-Trumbore da **t = 5**, u = v = 0.25: hay impacto porque u, v ≥ 0 y u + v ≤ 1.

## 6. Matriz normal

Escala (2, 1, 1), normal (0.707, 0.707, 0). `(M⁻¹)ᵀ` es escalar por (0.5, 1, 1): (0.354, 0.707, 0), normalizada **(0.447, 0.894, 0)**. Con M a secas saldría (0.894, 0.447, 0), que ya no es perpendicular.

## 7. Blinn-Phong

N (0,1,0), L (0.6,0.8,0), V (0,1,0). Difusa `N·L` = **0.8**. `H = normalizar(L+V)` = (0.316, 0.949, 0); especular `0.949^32` = **0.185**.

## 8. Skinning lineal

Vértice 10 cm hacia +X del codo, pesos 0.5 brazo y 0.5 antebrazo; el antebrazo gira 90° sobre Z. Con el brazo queda en (0.1, 0); con el antebrazo en (0, 0.1). Mezcla: **(0.05, 0.05)** respecto del codo, a 7.1 cm en vez de 10: el skinning lineal pierde volumen al doblar (los cuaterniones duales lo evitan).

## 9. Interpolación

slerp a la mitad entre 0° y 90° sobre el mismo eje: **45°**, a velocidad angular constante.

## 10. Costo con riesgo

Paso directo de 4 m con riesgo 3: `4·(1+3)` = **16**. Rodeo de 3 + 4 + 3 m sin riesgo: **10**. Se toma el rodeo. Como el costo nunca baja de la longitud, la distancia en línea recta sigue sin sobreestimar y A* sigue siendo óptimo.
