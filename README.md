# Home Weather Station

Estação meteorológica caseira com ESP32-S3 e sensor BMP280. Mede pressão atmosférica e temperatura, guarda o histórico na própria placa e mostra tudo em uma página web na rede local, sem depender de nuvem.

## Funcionalidades

- Leitura de pressão e temperatura a cada segundo
- Gravação do histórico em CSV a cada minuto, na memória flash (LittleFS)
- Retenção dos últimos 90 dias, com limpeza automática dos dados mais antigos
- Tendência barométrica (subindo, estável ou caindo), em hPa por 3 horas
- Página web com valores atuais, gráfico de pressão, últimos registros e download do CSV
- Reconexão automática ao Wi-Fi e relógio sincronizado por NTP

## Hardware

- Placa ESP32-S3 DevKitC-1 com 16 MB de flash e PSRAM octal
- Módulo BMP280 (I2C, endereço `0x76` ou `0x77`)

| BMP280 | ESP32-S3 |
| ------ | -------- |
| VCC    | 3V3      |
| GND    | GND      |
| SDA    | GPIO 8   |
| SCL    | GPIO 9   |

Se a sua placa tiver outra configuração de memória, ajuste `platformio.ini` e `partitions.csv`.

## Como usar

Você precisa do [PlatformIO](https://platformio.org/) (extensão do VS Code ou linha de comando).

1. Crie o arquivo de credenciais e preencha com os dados do seu Wi-Fi:

   ```sh
   cp include/secrets.example.h include/secrets.h
   ```

   O `secrets.h` é ignorado pelo git.

2. Grave o firmware e os arquivos da página web:

   ```sh
   pio run -t upload
   pio run -t uploadfs
   ```

3. Abra o monitor serial para descobrir o IP da placa:

   ```sh
   pio device monitor
   ```

4. Acesse `http://<ip-da-placa>/` no navegador.

> **Atenção:** `uploadfs` regrava toda a partição de arquivos e apaga o histórico. Baixe o CSV antes de atualizar a página web.

## Configuração

Os ajustes ficam em `include/config.h`:

| Constante            | Função                                    | Padrão       |
| -------------------- | ----------------------------------------- | ------------ |
| `I2C_SDA_PIN`        | Pino SDA                                  | `8`          |
| `I2C_SCL_PIN`        | Pino SCL                                  | `9`          |
| `SAMPLE_INTERVAL_MS` | Intervalo entre leituras                  | `1000`       |
| `LOG_INTERVAL_MS`    | Intervalo entre gravações no histórico    | `60000`      |
| `RETENTION_DAYS`     | Dias de histórico mantidos na placa       | `90`         |
| `PRESSURE_FACTOR`    | Fator multiplicador da pressão lida       | `1.01119`    |
| `TIMEZONE`           | Fuso horário                              | `BRT3`       |

O `PRESSURE_FACTOR` foi ajustado para a minha instalação. Use `1.0` para ver a leitura original do sensor, ou calcule o seu dividindo a pressão de uma referência confiável pela leitura original.

## Histórico

A placa grava um arquivo por dia (UTC) em `/history/` e apaga os dias que saem da janela de 90 dias. Isso ocupa cerca de um terço da partição de arquivos. Ao aumentar `RETENTION_DAYS` ou reduzir `LOG_INTERVAL_MS`, confira se o histórico ainda cabe: com uma gravação por minuto, são cerca de 40 KB por dia.

Para guardar dados por mais tempo, baixe o CSV periodicamente. Versões antigas usavam um único `/history.csv`, que é apagado ao instalar esta versão.

## API

| Rota                     | Resposta                                                     |
| ------------------------ | ------------------------------------------------------------ |
| `GET /`                  | Página web                                                   |
| `GET /api/latest`        | Leitura atual, tendência e estado da placa, em JSON          |
| `GET /api/history?hours=24` | Histórico em JSON (de 1 a 168 horas, padrão 24)           |
| `GET /history.csv`       | Download do histórico completo                               |

A placa pede a hora pela internet assim que conecta ao Wi-Fi e grava a primeira medição logo em seguida. Ao ligar sem internet depois de uma queda de energia, ela não sabe a hora e não grava nada até recebê-la. A tendência aparece após pelo menos 30 minutos de registros. A resposta de `/api/history` tem limite de tamanho: em períodos longos, os registros mais recentes podem ficar de fora. Para ter tudo, use o CSV.

A página e a API não têm autenticação. Use apenas em uma rede confiável.

## Testes

A lógica de retenção é testada no computador, sem a placa:

```sh
pio test -e native
```

Para testar na placa com 95 dias de dados falsos (o `uploadfs` apaga o histórico atual):

```sh
python3 tools/seed_history.py
pio run -t uploadfs
```

Depois, apague a pasta `data/history` para não enviá-la de novo.

## Licença

[MIT](LICENSE)
