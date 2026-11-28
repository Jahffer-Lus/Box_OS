# BOX CODE — APP #004

Aplicativo de identificação de hardware, inspirado no reconhecimento de placas do Arduino IDE.

## Objetivo
Mostrar dados do chip em que o BOX OS está executando, por exemplo:
- Chip e modelo
- Revisão
- Número de núcleos
- Frequência de CPU
- Flash e RAM livre

## API necessária
O protótipo espera que o BOX App Engine ofereça `BOX.hardware.info()`, retornando um objeto com campos como `chip`, `model`, `revision`, `cores`, `cpuMHz`, `flashBytes` e `freeHeapBytes`.

**Status:** protótipo. A API de hardware ainda precisa ser implementada no firmware do BOX OS.
