# Privacidad, consentimiento y servicios

- Nadie es fotografiado, escaneado ni grabado sin consentimiento escrito.
- Capturas crudas (`data/captures/`) y transcripciones (`data/transcripts/`) no se suben a git.
- Guardar lo mínimo; borrar el audio después de transcribir (la aplicación lo hace; la respuesta sintetizada queda en la carpeta temporal del sistema hasta la siguiente).
- La transcripción de cada orden queda en `data/transcripts/commands.csv`, en la máquina; borrar el archivo la elimina.
- Para eliminar los datos de una persona: borrar sus carpetas, sus filas en los CSV y su avatar si lo pide.
- Ninguna clave en el código ni en el repo.

## Consentimientos

| Persona | Qué autoriza (rostro, cuerpo, voz) | Fecha | Firma o evidencia | Retirado |
|---|---|---|---|---|

## Servicios usados

| Servicio | Local o remoto | Costo | Límites | Qué datos retiene |
|---|---|---|---|---|
| whisper.cpp | local | 0 | CPU | ninguno fuera de la máquina |
| Piper | local | 0 | CPU | ninguno fuera de la máquina |
| Ollama | local | 0 | memoria y CPU | ninguno fuera de la máquina |
