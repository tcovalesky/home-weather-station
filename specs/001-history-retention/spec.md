# 001: Retenção do histórico

**Status:** concluída

## Problema
O histórico cresce cerca de 36 KB por dia, sem limite. Em uns 9 meses de uso contínuo, a partição de 9,9 MB enche e a placa para de gravar novas medições, sem nenhum aviso na página. Resolver agora evita perder dados depois e vale para qualquer pessoa que montar a estação a partir do repositório público.

## Comportamento esperado
A placa guarda sempre os últimos 90 dias de medições, uma por minuto, e descarta sozinha as mais antigas. Ela pode ficar ligada por anos sem manutenção. A página, a API e o download do CSV continuam funcionando como hoje.

## Critérios de aceite
- [x] CA1: Dado um histórico com mais de 90 dias, quando a placa grava novas medições, então todas as gravadas nos últimos 90 dias continuam disponíveis em `/history.csv`.
- [x] CA2: Dado um histórico com mais de 90 dias, quando a limpeza automática acontece, então não resta em `/history.csv` nenhuma medição com mais de 92 dias.
- [x] CA3: Dado o uso contínuo com uma gravação por minuto por mais de 1 ano, quando o histórico está no tamanho máximo, então ele ocupa no máximo metade da partição e novas medições continuam sendo gravadas.
- [x] CA4: Dada uma limpeza ou um download de `/history.csv` em andamento, mesmo com rede lenta, quando chega a hora de gravar, então o intervalo entre duas medições gravadas não passa de 2 minutos.
- [x] CA5: Dado que a energia caiu em qualquer momento, inclusive durante a limpeza, quando a placa religa, então as medições dos últimos 90 dias já gravadas continuam disponíveis e a gravação é retomada após a sincronização do relógio.
- [x] CA6: Dado um histórico de 90 dias, quando a página é aberta com o período de 24 h, então gráfico e tabela carregam em até 5 segundos.
- [x] CA7: Dado qualquer tamanho de histórico, quando `/history.csv` é baixado, então vem um único arquivo, com um só cabeçalho, as colunas atuais e as medições em ordem de gravação.

## Casos de erro e limites
- Sem relógio sincronizado, nada é gravado (como hoje) e nada é apagado.
- Se a placa ficar desligada por muito tempo, as medições com mais de 90 dias são descartadas depois que ela religar e sincronizar o relógio.
- Se a limpeza falhar, a placa registra o erro no monitor serial, continua medindo e tenta de novo depois.
- O limite de espaço do CA3 vale para o intervalo padrão de gravação, de 1 minuto.
- O histórico gravado pela versão anterior não precisa ser preservado, mas não pode continuar ocupando espaço.

## Fora de escopo
- Resumir dados antigos em médias por hora ou por dia.
- Preservar o histórico ao atualizar a página com `uploadfs`.
- Corrigir o corte de `/api/history` em períodos acima de cerca de 2 dias.
- Configurar a retenção pela página web.
- Backup automático fora da placa.
