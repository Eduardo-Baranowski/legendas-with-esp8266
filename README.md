# Legenda no OLED

Projeto novo para enviar texto do celular a um OLED SSD1306 ligado a um ESP8266.

O sketch `display.ino.ino` existente fica fora deste projeto e não é alterado.

## Primeira etapa

O ESP8266 cria sua própria rede Wi-Fi de 2,4 GHz e hospeda a página. O celular se conecta diretamente a ela; não é necessário roteador, internet ou placa Wi-Fi adicional para enviar texto digitado. Não é preciso instalar um aplicativo.

## Estrutura

- `esp8266/legenda_oled/legenda_oled.ino`: firmware do ESP8266, servidor HTTP local e desenho no OLED.
- `esp8266/legenda_oled/ap_config.example.h`: modelo para configurar o nome e a senha da rede criada pelo ESP8266.

## Preparação no Arduino IDE

1. Copie `esp8266/legenda_oled/ap_config.example.h` para `esp8266/legenda_oled/ap_config.h`.
2. Se quiser, altere o nome e a senha da rede em `ap_config.h`.
3. Abra `esp8266/legenda_oled/legenda_oled.ino` no Arduino IDE, selecione sua placa ESP8266 e grave.
4. Conecte o Android à rede `Legenda-OLED` (ou ao nome configurado) e mantenha-se conectado mesmo quando o Android avisar que ela não tem internet.
5. No Chrome, abra `http://192.168.4.1`.

O firmware usa SDA no GPIO14 (D5) e SCL no GPIO4 (D2, em placas NodeMCU/Wemos D1 mini), com endereço I²C `0x3C`. Os números GPIO evitam depender dos aliases `D5` e `D2` definidos apenas por alguns perfis de placa.

## Voz e música

A página oferece reconhecimento de voz em navegadores que implementam a API Web Speech e mantém a digitação como alternativa. No Chrome para Android, a API é compatível; alguns navegadores processam o áudio em um serviço remoto, então a transcrição pode precisar de internet e o áudio pode sair do celular. A rede criada pelo ESP8266 é local e não fornece internet. Reconhecer letras cantadas também é menos confiável que transcrever fala.

Se a transcrição por voz precisar de internet, uma alternativa é criar um hotspot pelo Arch Linux. A placa Wi-Fi precisa suportar modo AP; confira `iw list` e procure `AP` em `Supported interface modes`. Para compartilhar também a internet, o computador precisa ter uma conexão de internet disponível e o NetworkManager pode configurá-la como hotspot.
