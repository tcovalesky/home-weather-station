# Plano: 001 Retenção do histórico

## Abordagem
Trocar o CSV único por um arquivo por dia (UTC) em `/history/`, com cerca de 36 KB cada. Limpar passa a ser apagar o arquivo de um dia vencido, sem reescrever dados.

## Decisões
- **Um arquivo por dia.** Descartado: reescrever o CSV único, que é lento, gasta a flash e exige espaço para uma cópia. Descartado: arquivo circular binário, que complica a leitura e a recuperação após queda de energia.
- **Apagar só dias inteiramente fora dos 90 dias.** Com a placa ligada, nada passa de cerca de 91 dias (CA1, CA2).
- **Apagar no máximo um arquivo por gravação, depois de gravar.** A limpeza nunca segura as medições (CA4). Após meses desligada, leva até cerca de 90 minutos para terminar. Se falhar, tenta no minuto seguinte.
- **Ler só os dias necessários.** A consulta de 24 h abre 2 arquivos (CA6), e a inicialização lê só os 2 últimos dias para a tendência.
- **Montar `/history.csv` durante o envio.** Um cabeçalho e depois os dias em ordem, sem arquivo temporário (CA7).
- **Remover o `/history.csv` antigo ao ligar**, como combinado na spec.
- **Medir e gravar entre os pedaços do CSV enviado.** O envio percorre uma cópia da lista de dias, porque a gravação e a limpeza podem alterá-la no meio. Descartado: servidor assíncrono ou tarefa separada, que exigem dependência nova ou controle de concorrência.

## Arquivos afetados
- `include/history_policy.h` (novo): lógica pura de nome do arquivo, dia vencido e dias de uma consulta.
- `src/main.cpp`, `src/storage.cpp`, `src/webserver.cpp`, `include/common.h`, `include/config.h`: gravação, limpeza, leitura e `RETENTION_DAYS = 90`.
- `test/` e `platformio.ini`: testes no computador, em um ambiente `native`. A placa continua sendo o ambiente padrão.
- `tools/seed_history.py` (novo): gera histórico falso para testar na placa sem esperar 90 dias.
- `README.md`: explicar a retenção.

## Riscos
- **Dependência nova, só de desenvolvimento:** o PlatformIO baixa a plataforma `native` e o Unity. Aprovar este plano autoriza isso.
- **Baixar o CSV completo (cerca de 3,3 MB) pausava as medições.** Medido na placa: de 10 a 89 s, conforme o Wi-Fi. Por isso o CA4 passou a incluir o download. As outras páginas continuam esperando o download terminar.
- **Um relógio errado, muito no futuro, apagaria dados válidos.** Aceito, porque a hora vem só do NTP.

## Como verificar
- **No computador:** CA1, CA2 e CA3, simulando mais de 400 dias, com viradas de dia e placa desligada.
- **Na placa, com você:** CA4 a CA7, com histórico falso de 95 dias, tempo de carga da página, download do CSV e cortes de energia. O `uploadfs` desse teste apaga o histórico atual.

## Ao começar
Marcar a spec como aprovada, copiar este plano para `specs/001-history-retention/plan.md`, criar `tasks.md` e implementar uma tarefa por vez.
