# Voz

Código: `src/voice/`, `src/ai/OllamaModel.cpp`. Pruebas: `tests/test_voice.cpp`; cadena completa: `twin_voice_check`.

## Flujo

C -> micrófono (miniaudio) -> detector de turno -> WAV temporal -> whisper.cpp -> texto y confianza -> Ollama o frases fijas -> comando validado -> respuesta con datos del motor -> Piper -> reproducción y visemas.

La transcripción y la interpretación corren en otro hilo; la simulación solo se toca desde el principal. Los programas externos reciben el texto del usuario por archivos, nunca en la línea de comandos. El audio grabado se borra al transcribir.

## Decisiones

- **Turno:** empieza con 100 ms por encima de un umbral de energía y termina tras 1.1 s de silencio; máximo 15 s; si nadie habla en 6 s, se cancela.
- **Confianza:** promedio de la probabilidad de las palabras; por debajo de 0.4 se pide repetir.
- **Modelo:** el código separa las partes de la frase; `qwen2.5:1.5b` elige una intención por parte de una lista cerrada. Si no responde, se usan las frases fijas. Una parte negada nunca se ejecuta.
- **Continuidad:** sin las herramientas, o si fallan, la aplicación sigue; las órdenes se pueden escribir.

## Visemas

Ocho formas: reposo, A, E-I, O, U, M-B-P, F-V y lengua (demás consonantes). Los tiempos son **estimados**: se reparten las letras del texto sobre la duración del audio, con vocales y pausas más largas. No hay alineación fonema a fonema; el desfase debe observarse y anotarse. Con **U** se compara con y sin sincronización. La boca del avatar se mueve con la mandíbula y las comisuras (`applyViseme`).

## Evaluación con voz sintética (2026-11-25)

`twin_voice_check`: 17 frases dichas por Piper y transcritas por Whisper. Resultados en `data/experiments/voice_synthetic.csv`.

| | Resultado |
|---|---|
| Intención correcta, Ollama | 16 de 17 |
| Intención correcta, frases fijas | 13 de 17 |
| Transcripción | 1.5 a 2.1 s |
| Interpretación | 0.5 a 0.7 s (4.4 s la primera, al cargar) |
| Síntesis | 0.8 s para una respuesta de dos frases |

**No sirve como validación:** la voz es de máquina, sin ruido, son pocas frases y las instrucciones del modelo se ajustaron mirando este mismo conjunto. El enunciado pide 3 hablantes, ruido y matriz de confusión: ver [TESTING.md](TESTING.md). Medido en un Intel Core Ultra 9 285H, solo CPU, con otros programas abiertos.

## Limitaciones

- Los comandos aún leen palabras de la frase (lugar, "apaga", "incendio"): el modelo puede acertar la intención y el comando pedir que se aclare.
- Sin interrupción hablando encima: se interrumpe con C.
- Umbral de ruido fijo.
- Desde que se deja de hablar hasta la acción pasan unos 3.5 s (incluye el 1.1 s de silencio).
