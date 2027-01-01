# Tarefas: 002 Relógio sempre certo

- [x] T1: Lógica pura de quando pedir a hora e quando gravar, com testes no computador (atende: CA1, CA2, CA4, CA5)
  - Verificação: `pio test -e native` passa.
- [x] T2: Pedir, confirmar e usar a hora no firmware (atende: CA1 a CA6)
  - Verificação: `pio run` compila sem avisos novos.
- [x] T3: Atualizar o README
  - Verificação: leitura.
- [x] T4: Validar reinícios pelo USB na placa (atende: CA2)
  - Verificação: em vários reinícios, primeira gravação em até 30 s e horário igual ao do computador.
- [x] T5: Validar queda de energia e falta de internet (atende: CA1, CA4, CA5, CA6)
  - Verificação: roteiro com a tomada e com a internet do roteador desligada.
- [x] T6: Medir o relógio por 24 horas (atende: CA3)
  - Verificação: diferença máxima de 5 s em relação ao computador.
  - Resultado: diferença menor que 1,5 s em 1.144 leituras. Entre 19h e 00h de 31/12/2026, o Wi-Fi da placa ficou ruim e quase não houve leituras. Aceito com essa ressalva, porque a hora estava certa antes, durante e depois desse período, com a placa ligada por 35 horas.

## Limites da validação
- CA4 e CA5 foram testados na placa sem Wi-Fi. O caso "Wi-Fi ligado, mas sem internet" só foi coberto pelos testes no computador.
- CA6 foi conferido na página com respostas simuladas e, na placa, pelo valor de `time_synced`.
