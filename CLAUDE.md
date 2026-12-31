# Home Weather Station

- Avise e peça confirmação antes de `pio run -t uploadfs`: ele apaga o histórico da placa.
- Não deixe um monitor serial reabrindo a porta sozinho: isso reiniciou a placa em ciclo.
- Se a placa não voltar, procure `boot:0x3 (DOWNLOAD)` no serial. Só o botão RST a tira desse modo.
- Credenciais ficam só em `include/secrets.h`, que nunca entra no git.
- Rode `pio test -e native` antes de cada commit que mude o firmware.
