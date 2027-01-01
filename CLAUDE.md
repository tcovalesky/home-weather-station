# Home Weather Station

- Avise e peça confirmação antes de `pio run -t uploadfs`: ele apaga o histórico da placa.
- Não deixe um monitor serial reabrindo a porta sozinho: isso reiniciou a placa em ciclo.
- Se a placa não voltar, procure `boot:0x3 (DOWNLOAD)` no serial. Só o botão RST a tira desse modo.
- Credenciais ficam só em `include/secrets.h`, que nunca entra no git.
- Rode `pio test -e native` antes de cada commit que mude o firmware.
- Queda de energia e botão RST apagam a hora da placa. Reinício pelo USB mantém.
- Para testar sem rede, peça para eu bloquear a placa no app do TP-Link. Isso derruba o Wi-Fi inteiro dela, não só a internet.
