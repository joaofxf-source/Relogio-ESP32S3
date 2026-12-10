# Relógio ESP32-S3

Firmware e prévia de interface para o módulo Guition JC3248W535C, com display AXS15231B 320x480, touch capacitivo, relógio NTP, clima, BLE e configurador móvel.

Versão atual do firmware: **6.0**.

## Bibliotecas

Instale estas bibliotecas pelo Arduino IDE ou Arduino CLI:

- **ArduinoJson 7.x**
- **GFX Library for Arduino 1.7.0**
- **OpenFontRender** (incluída como submódulo em `libraries/OpenFontRender`; clone com `--recurse-submodules`)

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

<https://rawcdn.githack.com/joaofxf-source/Relogio-ESP32S3/8c256b0cc1784c2310e98e1332759dc06fed84c3/config.html>

O configurador usa Web Bluetooth e organiza os controles em abas para relógio, clima, Wi-Fi e calendário. Abra a página em um navegador compatível, como Chrome no Android, conecte ao dispositivo **Relogio-ESP32S3** e salve as alterações. É possível informar a localização, cadastrar redes Wi-Fi adicionais e manter até oito eventos no calendário. O relógio mostra os eventos na visualização mensal e um lembrete na tela inicial no dia correspondente.

O relógio envia push de eventos do dia nos horários escolhidos, via ntfy.sh, quando conectado à internet. Para não instalar aplicativo, abra o cliente Web ntfy no navegador de cada aparelho, assine o mesmo tópico mostrado na aba Calendário e permita notificações. A entrega em segundo plano depende do suporte do navegador; quando necessário, mantenha a página aberta. O tópico aleatório é público para quem o conhecer, portanto deve ser tratado como uma senha. SMS exige um gateway de mensagens e conta de provedor; não faz parte do firmware.

Sem conexão, a hora continua avançando localmente; dados externos indisponíveis são apresentados como `-` ou marcadores neutros até a próxima atualização.

A data de upload exibida na tela é gravada no primeiro boot com horário NTP após cada firmware novo. Ela é persistida em NVS.

O calendário inclui uma prévia interativa com cores e tamanhos configuráveis. A aba também configura horários para notificações push via ntfy no navegador e alarmes visuais; no horário do alarme a tela inverte as cores até o primeiro toque, que o dispensa sem acionar um menu. A entrega em segundo plano pelo navegador depende do suporte do navegador; mantenha a página ntfy aberta quando necessário.

## Ícones

- Clima: set 6, **Google Weather — Outlined + Gradient**, do repositório [google-weather-icons](https://github.com/mrdarrengriffin/google-weather-icons).
- Wi-Fi: glifos de intensidade do repositório [polybar-wifi-ramp-icons](https://github.com/isaif/polybar-wifi-ramp-icons).
- Informação: ícone fornecido pelo usuário, rasterizado para o display.
- Notificações: ícone [2645897 do Flaticon](https://www.flaticon.com/br/icone-gratis/notificacao_2645897), fornecido pelo usuário e rasterizado para o display.
- Alarme: relógio analógico minimalista redesenhado em vetor no firmware a partir da referência fornecida.

Os assets são convertidos para RGB565/alpha e incorporados em `IconAssets.h`, portanto não dependem de arquivos externos durante a execução.

O ícone de condição atual considera também precipitação, chuva e cobertura de nuvens: uma garoa residual mínima da janela de 15 minutos não mantém o símbolo de chuva quando não há chuva mensurável no instante.
