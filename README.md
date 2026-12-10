# Relógio ESP32-S3

Firmware e prévia de interface para o módulo Guition JC3248W535C, com display AXS15231B 320x480, touch capacitivo, relógio NTP, clima, BLE e configurador móvel.

Versão atual do firmware: **1.2**.

## Bibliotecas

Instale estas bibliotecas pelo Arduino IDE ou Arduino CLI:

- **ArduinoJson 7.x**
- **GFX Library for Arduino 1.7.0**

Pelo Arduino CLI:

```powershell
arduino-cli lib install ArduinoJson "GFX Library for Arduino"
```

As bibliotecas `WiFi`, `WiFiClientSecure`, `HTTPClient`, `Wire`, `Preferences` e `BLE` fazem parte do core Espressif ESP32. Não é necessário instalar `TFT_eSPI`, `NimBLE` nem uma biblioteca QR adicional. O gerador QR está incluído em `qrcode_local.c` e `qrcode_local.h`, sob licença MIT, com o aviso em `qrcode_local.LICENSE.txt`.

## Placa

No Arduino IDE, selecione **ESP32S3 Dev Module** e use as opções equivalentes a:

- Core Espressif ESP32: 3.3.5 ou compatível com BLE do core 3.x
- Flash: 16 MB
- PSRAM: OPI PSRAM
- Particionamento: 16 MB, app de 3 MB (`app3M_fat9M_16MB`)

Com Arduino CLI, compile da pasta do projeto:

```powershell
arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" .
```

O sketch principal é `RelogioESP32_VS.ino`; `RelogioESP32S3.ino` contém a implementação.

## Credenciais Wi-Fi

As credenciais ficam fora do controle de versão. Copie `secrets.h.example` para `secrets.h` e preencha as quatro macros com suas redes. O arquivo `secrets.h` é ignorado pelo Git e não deve ser enviado ao repositório.

## Configurador Bluetooth

Depois de enviar o firmware, a tela Sobre mostra um QR para abrir o configurador HTTPS:

<https://rawcdn.githack.com/joaofxf-source/Relogio-ESP32S3/f9ba189d61383a3e4c09dd193dcc4444c15fc4fc/config.html>

O configurador usa Web Bluetooth. Abra a página em um navegador compatível, como Chrome no Android, conecte ao dispositivo **Relogio-ESP32S3** e salve as alterações. A cidade e as coordenadas são editadas separadamente; as coordenadas decimais alimentam a previsão Open-Meteo.

A data de upload exibida na tela é gravada no primeiro boot com horário NTP após cada firmware novo. Ela é persistida em NVS.

## Ícones

- Clima: set 6, **Google Weather — Outlined + Gradient**, do repositório [google-weather-icons](https://github.com/mrdarrengriffin/google-weather-icons).
- Wi-Fi: glifos de intensidade do repositório [polybar-wifi-ramp-icons](https://github.com/isaif/polybar-wifi-ramp-icons).
- Informação: ícone fornecido pelo usuário, rasterizado para o display.

Os assets são convertidos para RGB565/alpha e incorporados em `IconAssets.h`, portanto não dependem de arquivos externos durante a execução.

O ícone de condição atual considera também precipitação, chuva e cobertura de nuvens: uma garoa residual mínima da janela de 15 minutos não mantém o símbolo de chuva quando não há chuva mensurável no instante.
