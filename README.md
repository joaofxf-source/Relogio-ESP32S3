# Relógio ESP32-S3

Firmware e prévia de interface para o módulo Guition JC3248W535C, com display AXS15231B 320x480, touch capacitivo, relógio NTP, clima, BLE e configurador móvel.

Versão atual do firmware: **11.0**.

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

<https://rawcdn.githack.com/joaofxf-source/Relogio-ESP32S3/bacdd9912bd94590a37c0864f47941b0aa162a64/config.html>

O configurador usa Web Bluetooth e organiza os controles em abas para relógio, clima, Wi-Fi, calendário e alarme. Abra a página em um navegador compatível, como Chrome no Android, conecte ao dispositivo **Relogio-ESP32S3** e salve as alterações. Na aba Clima, escolha o ponto da previsão tocando no mapa ou arrastando o marcador; latitude e longitude são preenchidas automaticamente e podem também ser ajustadas manualmente. A aba Wi-Fi separa a prévia da conexão, a lista de redes salvas e o cadastro de novas redes. É possível manter até oito eventos no calendário, configurar até cinco alarmes diários, um alarme avulso e controlar cronômetro/temporizador. O menu do relógio identifica explicitamente os submenus Alarme, Cronômetro e Temporizador; a tela Wi-Fi também permite abrir as redes salvas na placa. O ícone de voltar tem tamanho e cor configuráveis; os ícones de alarme, cronômetro e temporizador também têm cor configurável.

O relógio envia push de eventos do dia nos horários escolhidos, via ntfy.sh, quando conectado à internet. Para não instalar aplicativo, abra o cliente Web ntfy no navegador de cada aparelho, assine o mesmo tópico mostrado na aba Calendário e permita notificações. A entrega em segundo plano depende do suporte do navegador; quando necessário, mantenha a página aberta. O tópico aleatório é público para quem o conhecer, portanto deve ser tratado como uma senha. SMS exige um gateway de mensagens e conta de provedor; não faz parte do firmware.

Sem conexão, a hora continua avançando localmente; dados externos indisponíveis são apresentados como `-` ou marcadores neutros até a próxima atualização.

A data de upload exibida na tela é gravada no primeiro boot com horário NTP após cada firmware novo. Ela é persistida em NVS.

O calendário inclui uma prévia interativa com cores e tamanhos configuráveis, além de feriados nacionais e estaduais consultados no serviço Nager.Date. O município é configurável como referência, mas a API não oferece feriados municipais; cadastre esses dias como eventos. Feriados aparecem como “FERIADO”, separados dos eventos.

A aba Alarme permite programar até cinco horários e descrições diárias; a descrição configurada aparece na faixa inferior quando o alarme toca. A tela inverte as cores até o primeiro toque, que dispensa o alarme sem acionar um menu. Alarmes da lista podem ser apagados diretamente no relógio e a exclusão sincroniza a lista BLE. Também há alarme avulso de uso único, cronômetro e temporizador, acessíveis pelo ícone de alarme e controláveis pelo relógio ou configurador. O cronômetro e o temporizador têm controles táteis de pausar, continuar e zerar, além de ajuste em horas, minutos e segundos. A aba Alarme permite personalizar cores e tamanhos dos números e ícones; a aba Relógio oferece uma cor global para aplicar a toda a interface. A tela Sobre registra data e hora do primeiro boot com sincronização de rede após cada firmware novo.

A tela de clima mostra também a previsão dos dois próximos dias. Se a atualização falhar, a leitura anterior é apagada e os dados de clima ficam ocultos até uma nova consulta bem-sucedida.

## Clima via USB do computador

O firmware tenta atualizar o clima a cada 30 minutos e descarta a leitura anterior quando a consulta falha. Também é possível forçar uma atualização pelo ícone no relógio ou pelo botão da aba Clima. Sem Wi-Fi, conecte a placa ao computador, feche o Monitor Serial e execute o relay PowerShell (o computador precisa ter internet):

```powershell
powershell -ExecutionPolicy Bypass -File .\UsbWeatherRelay.ps1 COM3
```

Mantenha a janela aberta enquanto quiser fornecer dados pelo USB. O relay consulta clima e feriados e usa o relógio do computador para sincronizar a hora da placa. Se o computador/relay não estiver disponível, o relógio continua funcionando normalmente e mantém o clima em branco até uma consulta bem-sucedida. Push de notificações e outros serviços não cobertos pelo relay continuam dependendo do Wi-Fi da placa.

## Ícones

- Clima: set 6, **Google Weather — Outlined + Gradient**, do repositório [google-weather-icons](https://github.com/mrdarrengriffin/google-weather-icons).
- Wi-Fi: glifos de intensidade do repositório [polybar-wifi-ramp-icons](https://github.com/isaif/polybar-wifi-ramp-icons).
- Informação: ícone fornecido pelo usuário, rasterizado para o display.
- Notificações: ícone [2645897 do Flaticon](https://www.flaticon.com/br/icone-gratis/notificacao_2645897), fornecido pelo usuário e rasterizado para o display.
- Alarme: relógio analógico minimalista redesenhado em vetor no firmware a partir da referência fornecida.

Os assets são convertidos para RGB565/alpha e incorporados em `IconAssets.h`, portanto não dependem de arquivos externos durante a execução.

O ícone de condição atual considera também precipitação, chuva e cobertura de nuvens: uma garoa residual mínima da janela de 15 minutos não mantém o símbolo de chuva quando não há chuva mensurável no instante.
