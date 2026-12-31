# Plano: 002 Relógio sempre certo

## Correção na spec (aprovar junto)
Eu errei uma premissa: o **botão RST apaga a hora**. No teste da spec 001, a placa voltou dele sem hora nenhuma. Quem mantém a hora antiga é o reinício pelo USB, como na gravação de firmware.
- **CA2 e CA4:** trocar "RST" por "reinício que mantém a hora, como a gravação de firmware".
- **CA5:** incluir o botão RST, que passa a valer como queda de energia: sem internet, não grava.

## Abordagem
Separar duas perguntas que hoje são uma só: "a placa tem alguma hora?" e "a hora foi confirmada pela internet desde que ligou?". Só a segunda libera a gravação imediata.

## Decisões
- **Pedir a hora assim que o Wi-Fi conecta**, sempre, mesmo que o relógio pareça válido. Descartado: pedir antes do Wi-Fi, porque o primeiro pedido falha e atrasa os seguintes.
- **Confirmar pelo aviso de sincronização do próprio ESP32.** Descartado: olhar se a data parece válida, que é a causa do bug atual.
- **Sem confirmação, refazer o pedido a cada 60 s.** Sozinho, o ESP32 espaça as tentativas em até 150 s, acima dos 2 minutos do CA4 e do CA5.
- **Depois de confirmada, acertar a hora a cada 1 hora.** O padrão desta versão é a cada 3 horas.
- **Gravar a primeira medição assim que a gravação for liberada**, e depois a cada minuto.
- **Sem internet, liberar após 60 s se houver hora antiga.** Sem hora nenhuma, continuar esperando.

## Arquivos afetados
- `include/clock_policy.h` (novo): lógica pura de quando pedir a hora e quando gravar.
- `src/network.cpp`: pedido, confirmação e nova tentativa.
- `src/main.cpp`: primeira gravação imediata.
- `src/webserver.cpp`: `time_synced` passa a significar "hora confirmada". A página já mostra "aguardando NTP" e não muda.
- `include/config.h`, `include/common.h`, `test/test_clock_policy/` (novo) e `README.md`.

## Riscos
- **30 segundos podem apertar com Wi-Fi fraco:** um pedido de hora perdido custa 15 s. Vou medir várias vezes.
- **A hora corrigida muda de uma vez**, então pode haver salto ou repetição no CSV, como a spec já aceita.
- Nenhuma dependência nova.

## Como verificar
- **No computador:** as regras de CA1, CA2, CA4 e CA5, incluindo a virada do contador interno após 49 dias.
- **Na placa, por mim:** CA2, com vários reinícios pelo USB, medindo o tempo até a primeira gravação e a diferença para o relógio do computador.
- **Na placa, com você:** CA1 com queda de energia. CA4, CA5 e CA6 com a internet do roteador desligada por alguns minutos e o Wi-Fi ligado.
- **CA3:** um script compara os relógios por 24 horas. O computador precisa ficar ligado e na mesma rede.

## Ao começar
Corrigir a spec e marcá-la como aprovada, copiar este plano para `specs/002-clock-sync/plan.md`, criar `tasks.md` e implementar uma tarefa por vez.
