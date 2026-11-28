# Avatares

Uno por integrante, de su propio cuerpo o rostro. Rostro estilizado permitido. Digitalizar a terceros requiere autorización ([PRIVACY.md](PRIVACY.md)).

## Requisitos

20+ articulaciones funcionales; clips de reposo, desplazamiento, giro y reacción; 6+ formas de boca (visemas); exportar a glTF.

Visemas propuestos: reposo/M-B-P, A, E-I, O, U, F-V, L-D-T.

## Ficha (copiar por persona)

| Etapa | Herramienta | Evidencia | Estado |
|---|---|---|---|
| Captura (fotos o escaneo) | | | [pendiente] |
| Malla | | | [pendiente] |
| Limpieza | | | [pendiente] |
| Retopología | | | [pendiente] |
| UV | | | [pendiente] |
| Texturas | | | [pendiente] |
| Rig (número de huesos) | | | [pendiente] |
| Animaciones | | | [pendiente] |
| Visemas | | | [pendiente] |

## Provisionales (2026-11-27)

`animation/AvatarMesh.cpp` genera cuatro personas con distinto color de piel, pelo, ropa y complexión. **No cumplen el requisito del enunciado** (cada avatar debe salir del integrante); sirven para tener el rig, la animación y los visemas funcionando.

## Formato para un avatar propio

Archivo `assets/avatars/avatarN.glb` o `.gltf` (N de 1 a 4):

- Huesos con estos nombres exactos: hips, spine, chest, neck, head, jaw, lip_l, lip_r, clavicle_l, arm_l, forearm_l, hand_l, clavicle_r, arm_r, forearm_r, hand_r, thigh_l, shin_l, foot_l, toe_l, thigh_r, shin_r, foot_r, toe_r.
- Huesos sin rotación de reposo; mira hacia +Z, Y arriba, en metros, pies en y = 0.
- Cada vértice con peso; se usan las 2 influencias mayores.
- Color por vértice (COLOR_0). **Todavía no se cargan texturas**; se agregan cuando se vea qué produce la herramienta de captura.
- Los clips son los del programa; los del archivo se ignoran.
- Alternativa: partir de `placeholder1.gltf` en Blender y reemplazar la malla conservando el esqueleto.

Si el archivo no cumple, la consola dice por qué y se usa el provisional.

## Clips y visemas

Clips: reposo, desplazamiento, giro y reacción (`animation/Animator.cpp`), con interpolación por slerp entre claves y fundido de 0.2 s al cambiar. El paso avanza según la distancia recorrida. Visemas: ocho, como rotación de la mandíbula y desplazamiento de las comisuras.
