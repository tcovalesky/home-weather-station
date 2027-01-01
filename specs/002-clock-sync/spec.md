# 002: Relógio sempre certo

**Status:** concluída

## Problema
Depois de um reinício que mantém a hora, como a gravação de firmware, a placa não confere essa hora pela internet. Nos testes da spec 001, ela ficou cerca de 70 segundos atrasada, e os registros saíram com o horário errado. Além disso, ao ligar, a placa leva de 1 a 2 minutos para gravar a primeira medição, o que aumenta o buraco no histórico a cada queda de energia.

## Comportamento esperado
Sempre que liga ou reinicia, a placa confere a hora assim que tem internet e começa a gravar logo em seguida. Enquanto fica ligada, ela continua se acertando sozinha. Quem olha a página sabe se a hora já foi confirmada.

## Critérios de aceite
- [x] CA1: Dado Wi-Fi e internet funcionando, quando a placa liga após uma queda de energia, então a primeira medição está gravada em até 30 segundos.
- [x] CA2: Dado Wi-Fi e internet funcionando, quando a placa passa por um reinício que mantém a hora, como a gravação de firmware, então a primeira medição está gravada em até 30 segundos, já com a hora confirmada, mesmo que a hora mantida estivesse errada.
- [x] CA3: Dada a hora confirmada e a internet funcionando, quando a placa fica ligada por 24 horas, então a diferença para a hora real nunca passa de 5 segundos.
- [x] CA4: Dado que a placa passou, sem internet, por um reinício que mantém a hora, quando passa 1 minuto sem confirmar a hora, então ela começa a gravar com a hora mantida, e a corrige em até 2 minutos depois que a internet volta.
- [x] CA5: Dado que a placa ligou sem internet após uma queda de energia ou pelo botão RST, que apagam a hora, quando ainda não recebeu a hora, então nada é gravado, e a primeira medição é gravada em até 2 minutos depois que a internet volta.
- [x] CA6: Dado que a hora ainda não foi confirmada desde que a placa ligou, quando a página é aberta, então ela mostra que está aguardando a hora, e passa a mostrar o relógio como sincronizado após a confirmação.

## Casos de erro e limites
- Se a internet cair com a placa ligada e a hora já confirmada, a gravação continua normalmente com a hora da placa.
- Corrigir a hora nunca interrompe a gravação. Se o relógio estava adiantado, alguns horários podem se repetir ou aparecer fora de ordem no CSV.
- Registros já gravados com a hora antiga não são reescritos.
- Se o sensor não tiver uma leitura válida, a regra atual de gravação não muda.
- Depois da primeira medição, o intervalo continua sendo de 1 minuto, e os limites da spec 001 continuam valendo.

## Fora de escopo
- Guardar medições feitas sem hora conhecida para acertar o horário depois.
- Manter a hora durante uma queda de energia, com bateria ou módulo de relógio.
- Mudar o fuso horário ou os servidores de hora pela página.
- Corrigir a gravação de 0 hPa e 0 °C quando o BMP280 não é encontrado.
