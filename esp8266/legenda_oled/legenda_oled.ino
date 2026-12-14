#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#include "ap_config.h"

constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr uint8_t OLED_SDA_GPIO = 14;  // D5 em NodeMCU / Wemos D1 mini
constexpr uint8_t OLED_SCL_GPIO = 4;   // D2 em NodeMCU / Wemos D1 mini

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
ESP8266WebServer server(80);

const char PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>Legenda no OLED</title>
  <style>
    body { max-width: 34rem; margin: 2rem auto; padding: 0 1rem; font: 1rem system-ui, sans-serif; }
    textarea { box-sizing: border-box; width: 100%; min-height: 7rem; padding: .75rem; font: inherit; }
    button { margin-top: .75rem; padding: .7rem 1rem; font: inherit; }
    #status { min-height: 1.5rem; }
  </style>
</head>
<body>
  <h1>Legenda no OLED</h1>
    <p>Use o microfone para transcrever fala ou digite uma frase.</p>
  <textarea id="caption" maxlength="140" placeholder="Sua legenda"></textarea>
  <br>
  <button id="microphone">Iniciar microfone</button>
  <button id="send">Enviar para o display</button>
  <p id="status" role="status"></p>
  <script>
    const input = document.querySelector('#caption');
    const status = document.querySelector('#status');
    const microphone = document.querySelector('#microphone');
    let pendingCaption = null;
    let sending = false;

    async function sendCaption(text) {
      pendingCaption = text;
      if (sending) return;

      sending = true;
      while (pendingCaption !== null) {
        const nextCaption = pendingCaption;
        pendingCaption = null;
        try {
          const response = await fetch('/legenda', {
            method: 'POST',
            headers: { 'Content-Type': 'text/plain; charset=utf-8' },
            body: nextCaption
          });
          if (!response.ok) throw new Error('Falha ao enviar');
          status.textContent = 'Legenda enviada ao ESP8266.';
        } catch (_) {
          status.textContent = 'Não consegui falar com o ESP8266.';
          pendingCaption = null;
        }
      }
      sending = false;
    }

    document.querySelector('#send').addEventListener('click', () => {
      const text = input.value.trim();
      if (!text) {
        status.textContent = 'Digite uma frase primeiro.';
        return;
      }
      sendCaption(text);
    });

    const SpeechRecognition = window.SpeechRecognition || window.webkitSpeechRecognition;
    if (!SpeechRecognition) {
      microphone.disabled = true;
      status.textContent = 'Este navegador não oferece reconhecimento de voz. Use o campo de texto.';
    } else {
      const recognition = new SpeechRecognition();
      let listening = false;
      recognition.lang = 'pt-BR';
      recognition.continuous = true;
      recognition.interimResults = true;

      recognition.onresult = (event) => {
        let transcript = '';
        for (let i = 0; i < event.results.length; i++) {
          transcript += event.results[i][0].transcript;
        }
        const text = transcript.trim().slice(-140);
        if (text) {
          input.value = text;
          status.textContent = 'Transcrevendo…';
          sendCaption(text);
        }
      };

      recognition.onerror = (event) => {
        listening = false;
        microphone.textContent = 'Iniciar microfone';
        const recognitionErrors = {
          'network': 'Serviço de voz sem conexão com a internet',
          'not-allowed': 'Chrome bloqueou o acesso ao microfone; confira a permissão do site',
          'service-not-allowed': 'Serviço de reconhecimento de voz indisponível',
          'no-speech': 'Nenhuma fala detectada'
        };
        status.textContent = (recognitionErrors[event.error] || 'Erro no reconhecimento') +
          ' (' + event.error + ').';
      };

      recognition.onstart = () => {
        status.textContent = 'Microfone ativo. Fale perto do celular.';
      };

      recognition.onend = () => {
        if (!listening) {
          microphone.textContent = 'Iniciar microfone';
          return;
        }
        setTimeout(() => {
          if (listening) {
            try { recognition.start(); }
            catch (error) {
              listening = false;
              microphone.textContent = 'Iniciar microfone';
              const name = error && error.name ? error.name : 'erro desconhecido';
              status.textContent = 'Falha ao retomar o microfone (' + name + '). Recarregue a página e tente novamente.';
            }
          }
        }, 300);
      };

      microphone.addEventListener('click', () => {
        if (listening) {
          listening = false;
          recognition.stop();
          microphone.textContent = 'Iniciar microfone';
          status.textContent = 'Microfone parado.';
          return;
        }
        input.value = '';
        listening = true;
        microphone.textContent = 'Parar microfone';
        status.textContent = 'Pedindo acesso ao microfone…';
        try { recognition.start(); }
        catch (error) {
          listening = false;
          microphone.textContent = 'Iniciar microfone';
          const name = error && error.name ? error.name : 'erro desconhecido';
          let hint = 'Tente recarregar a página.';
          if (name === 'InvalidStateError') {
            hint = 'O reconhecimento já estava ativo. Recarregue a página e tente novamente.';
          } else if (name === 'NotAllowedError' || name === 'SecurityError') {
            hint = 'O Chrome bloqueou o microfone; confira a permissão do site e a segurança do endereço.';
          }
          status.textContent = 'Falha ao iniciar o microfone (' + name + '). ' + hint;
        }
      });
    }
  </script>
</body>
</html>
)HTML";

void showMessage(const String &message) {
  String oledText = message;

  // A fonte padrão do Adafruit_GFX não decodifica UTF-8; remove os acentos comuns.
  const char *from[] = {
      "á", "à", "ã", "â", "ä", "Á", "À", "Ã", "Â", "Ä",
      "é", "è", "ê", "ë", "É", "È", "Ê", "Ë",
      "í", "ì", "î", "ï", "Í", "Ì", "Î", "Ï",
      "ó", "ò", "õ", "ô", "ö", "Ó", "Ò", "Õ", "Ô", "Ö",
      "ú", "ù", "û", "ü", "Ú", "Ù", "Û", "Ü", "ç", "Ç"};
  const char *to[] = {
      "a", "a", "a", "a", "a", "A", "A", "A", "A", "A",
      "e", "e", "e", "e", "E", "E", "E", "E",
      "i", "i", "i", "i", "I", "I", "I", "I",
      "o", "o", "o", "o", "o", "O", "O", "O", "O", "O",
      "u", "u", "u", "u", "U", "U", "U", "U", "c", "C"};
  for (size_t i = 0; i < sizeof(from) / sizeof(from[0]); ++i) {
    oledText.replace(from[i], to[i]);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(true);
  display.setCursor(0, 0);
  display.print(oledText);
  display.display();
}

void handleHome() {
  server.send_P(200, "text/html; charset=utf-8", PAGE);
}

void handleCaption() {
  String caption = server.arg("plain");
  caption.trim();

  if (caption.length() == 0) {
    server.send(400, "text/plain; charset=utf-8", "Texto vazio");
    return;
  }

  showMessage(caption);
  Serial.println("Legenda recebida:");
  Serial.println(caption);
  server.send(200, "text/plain; charset=utf-8", "OK");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(OLED_SDA_GPIO, OLED_SCL_GPIO);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("Display nao encontrado");
    for (;;) delay(10);
  }

  showMessage("Iniciando rede do ESP...");
  WiFi.mode(WIFI_AP);

  if (!WiFi.softAP(AP_SSID, AP_PASSWORD, 6)) {
    showMessage("Falha ao iniciar a rede Wi-Fi.");
    Serial.println("Falha ao iniciar a rede Wi-Fi.");
    return;
  }

  server.on("/", HTTP_GET, handleHome);
  server.on("/legenda", HTTP_POST, handleCaption);
  server.begin();

  Serial.print("Rede Wi-Fi: ");
  Serial.println(AP_SSID);
  Serial.print("IP da pagina: http://");
  Serial.println(WiFi.softAPIP());
  showMessage("Aguardando texto do celular...");
}

void loop() {
  server.handleClient();
}
