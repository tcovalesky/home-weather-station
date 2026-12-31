# Tarefas: 001 Retenção do histórico

- [x] T1: Lógica pura de dias e retenção, com testes no computador (atende: CA1, CA2, CA3)
  - Verificação: `pio test -e native` passa, incluindo a simulação de mais de 400 dias.
- [x] T2: Gravar, limpar e ler o histórico em arquivos diários (atende: CA1 a CA7)
  - Verificação: `pio run` compila sem avisos novos.
- [x] T3: Gerador de histórico falso para teste na placa (apoia: CA4 a CA7)
  - Verificação: `python3 tools/seed_history.py` gera 95 dias, e `pio run -t buildfs` monta a imagem.
- [x] T4: Explicar retenção e testes no README
  - Verificação: leitura; comandos conferidos.
- [x] T5: Continuar medindo durante o download do CSV (atende: CA4)
  - Verificação: em um download forçado a mais de 2 minutos, o intervalo entre gravações não passa de 2 minutos.
- [x] T6: Validar na placa (atende: CA4 a CA7)
  - Verificação: roteiro com histórico falso, tempo de carga, download do CSV e cortes de energia.
