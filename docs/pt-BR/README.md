# AI Usage Visualizer

[![English](https://img.shields.io/badge/lang-en-blue)](../../README.md)
[![Português](https://img.shields.io/badge/lang-pt--BR-green)](README.md)
[![CI](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml/badge.svg)](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml)
[![Licença: MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-yellow)](../../LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)](../../platformio.ini)
[![LVGL 8.3](https://img.shields.io/badge/LVGL-8.3-blue)](https://github.com/lvgl/lvgl/tree/v8.3.11)

Um painel open-source com ESP32 e tela sensível ao toque para acompanhar o uso do Claude Code e do OpenAI Codex em tempo real, feito com LVGL e com simulador nativo para macOS e Linux.

Ele mantém o uso de 5 horas e semanal das duas ferramentas visível em uma tela pequena, fora do editor e do terminal.

![Painel com uso simulado do Claude Code e do OpenAI Codex](../images/dashboard-pt-BR.png)

*Imagem gerada pelo código da interface com dados simulados. Não é a foto de uma placa.*

> [!IMPORTANT]
> A placa lê o consumo de uma API HTTP fornecida por você. Este repositório não inclui essa API nem se conecta a contas do Claude ou da OpenAI. Consulte o [contrato da API](#contrato-da-api).

## Situação

| Área | Estado |
| --- | --- |
| Painel, cenários de demonstração e simulador para macOS e Linux | Implementado |
| Wi-Fi por microSD ou USB, formulário web e consulta à API | Implementado, com validação em placa física pendente |
| Interface em inglês e português do Brasil | Implementado |
| Calibração do touch e conferência do display na placa | Planejado |
| Firmware compilado no GitHub Releases | Planejado, após a validação do hardware |

## Hardware

| Placa | Display e touch | Estado |
| --- | --- | --- |
| ESP32-2432S028R (Cheap Yellow Display) | ILI9341 320 × 240, XPT2046 | O firmware compila. A validação física está pendente. |

As placas vendidas com esse nome têm revisões diferentes. Confira a sua antes de gravar. Para outra revisão, ajuste o controlador do display e os pinos em `platformio.ini`.

| Dispositivo | Pinos GPIO |
| --- | --- |
| TFT no HSPI | SCLK 14, MOSI 13, MISO 12, CS 15, DC 2, iluminação 21 |
| microSD no VSPI, durante a inicialização | SCLK 18, MOSI 23, MISO 19, CS 5 |
| XPT2046 no VSPI | SCLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 |

Na primeira execução, confira a iluminação, a orientação, as cores e os quatro cantos do touch. Os limites do touch em `readTouch`, no arquivo `src/platform/cyd.cpp`, são provisórios.

## Instalação

São necessários Git, Make, um compilador C++ e Python 3 com pip. O simulador também precisa do SDL2 2.32 ou de uma versão 2.x posterior.

No macOS:

```bash
xcode-select --install   # se as ferramentas não estiverem instaladas
brew install sdl2
```

No Ubuntu 26.04:

```bash
sudo apt install git build-essential python3-pip libsdl2-dev
sudo usermod -aG dialout "$USER"   # acesso à placa por USB
```

Saia da sessão e entre de novo para o grupo `dialout` valer. O SDL2 do Ubuntu 24.04 é mais antigo do que o simulador exige, mas o sistema consegue compilar o firmware.

Depois, em qualquer um dos sistemas:

```bash
git clone https://github.com/euMts/ai-usage-visualizer.git
cd ai-usage-visualizer
make setup
```

`make setup` instala o CMake e o PlatformIO em `.tools/`. Os primeiros builds baixam as bibliotecas nas versões fixadas.

## Comandos

| Comando | Resultado |
| --- | --- |
| `make run` | Compila e abre o simulador no maior tamanho 4:3 que couber |
| `make run SCALE=1` | Abre em 320 × 240. Aceita de 1 a 5 |
| `make simulator` | Compila `build/visualizer.app` no macOS ou `build/visualizer` no Linux |
| `make firmware` | Compila `.pio/build/cyd/firmware.bin` |
| `make upload` | Compila e grava a placa por USB |
| `make wifi` | Envia o nome e a senha do Wi-Fi por USB |
| `make monitor` | Abre o monitor serial em 115200 baud |

Com mais de uma porta serial, informe qual usar. No Linux, costuma ser `/dev/ttyUSB0`:

```bash
make upload PLATFORMIO_UPLOAD_PORT=/dev/cu.usbserial-XXXX
make wifi PORT=/dev/cu.usbserial-XXXX
make monitor PLATFORMIO_MONITOR_PORT=/dev/cu.usbserial-XXXX
```

Feche o monitor serial antes de gravar ou executar `make wifi`. O aviso do TFT_eSPI sobre `TOUCH_CS` é esperado porque o controlador de touch tem um driver próprio.

O simulador mostra **SIMULADO** e percorre três cenários locais com **Alternar**. Ele não consulta a API.

## Configuração da placa

### Wi-Fi

Use uma rede de 2,4 GHz. O nome aceita até 32 bytes, e a senha, de 8 a 64 bytes. Deixe a senha vazia para uma rede aberta.

- **USB.** Execute `make wifi` e informe os dados. Use o comando novamente para trocar de rede.
- **microSD.** Em um cartão FAT32, crie `wifi.txt` em UTF-8 sem BOM, com o nome da rede na primeira linha e a senha na segunda. Insira o cartão com a placa desligada e ligue-a. A placa só lê o arquivo quando não há Wi-Fi salvo. Depois, apague o arquivo, pois ele contém a senha em texto claro.

### API

1. Depois de conectar, a placa mostra um endereço, o usuário `admin` e uma senha que muda a cada reinicialização. Toque em **Configurar** para vê-los novamente.
2. Abra o endereço em um aparelho na mesma rede.
3. Informe a URL completa e a chave da API e selecione **Salvar e consultar**. Para manter a chave salva, deixe o campo vazio sem mudar a URL.

O formulário usa HTTP com autenticação Basic, então a chave passa pela rede em texto claro. Use-o somente em uma rede confiável. A placa guarda os dados do Wi-Fi, a URL e a chave na flash, sem criptografia. Consulte a [política de segurança](SECURITY.md).

### Idioma

Toque em **EN** ou **PT** no topo do painel ou escolha o idioma no formulário web. Na primeira inicialização, toque em **Back** para chegar ao botão. A placa salva a escolha e começa em inglês por padrão.

O simulador começa em português quando esse é o idioma preferido do sistema e em inglês nos demais casos. `make wifi` segue a variável `LANG` do terminal.

## Contrato da API

A placa envia uma requisição GET ao salvar, ao reconectar e 60 segundos após cada consulta.

```http
GET /usage HTTP/1.1
Authorization: Bearer SUA_CHAVE
Accept: application/json
```

Responda com HTTP 200 e até 1 KiB de JSON. Os consumos são percentuais inteiros de 0 a 100. Envie o horário em HH:MM, no fuso que deseja exibir.

```json
{
  "claude": {"fiveHours": 64, "weekly": 38},
  "codex": {"fiveHours": 27, "weekly": 52},
  "updatedAt": "14:32"
}
```

Use uma URL direta, sem redirecionamentos, parâmetros ou fragmentos. HTTPS exige um certificado de autoridade pública e acesso a `pool.ntp.org` para ajustar o relógio. Para um servidor local, use o endereço do computador na rede, como `http://192.168.1.10:8000/usage`.

| Tela | Significado |
| --- | --- |
| Chave inválida | HTTP 401 ou 403 |
| JSON inválido | A resposta não segue o contrato |
| Offline | A requisição falhou ou retornou outro status |

A última leitura válida continua na tela após um erro. A cor da barra e o texto acompanham o consumo: **Sem uso** em 0%, **Bem** a partir de 1%, **Alerta** a partir de 60%, **Risco alto** a partir de 85% e **Esgotado** em 100%. Essas faixas são escolhas do projeto.

## Estrutura do projeto

| Caminho | Função |
| --- | --- |
| `src/ui/` | Painel e fontes, compartilhados entre a placa e o simulador |
| `src/i18n/` | Textos da interface nos dois idiomas |
| `src/services/` | Modelo de consumo, cenários de demonstração e validação do JSON |
| `src/platform/` | Display, touch, Wi-Fi, formulário web e requisições à API |
| `simulator/` | Janela e desenho em alta resolução com SDL2, usando Core Graphics e Core Text no macOS e stb no Linux |
| `include/` | Configuração do LVGL e versão do firmware |
| `tools/` | Script de configuração do Wi-Fi e dependências Python |

O código usa C++, o framework Arduino para ESP32, LVGL, TFT_eSPI e XPT2046_Touchscreen. As versões estão fixadas em `platformio.ini`, `CMakeLists.txt` e `tools/requirements.txt`.

## Contribuições

Leia o [guia de contribuição](CONTRIBUTING.md) e o [Código de Conduta](CODE_OF_CONDUCT.md). Relatos de testes em placas físicas são especialmente úteis. As mudanças estão no [changelog](CHANGELOG.md).

## Apoie o projeto

Você pode apoiar o desenvolvimento pelo [Buy Me a Coffee](https://www.buymeacoffee.com/euMts).

## Licença

O código está disponível sob a [Licença MIT](../../LICENSE). As dependências e fontes mantêm suas próprias licenças, listadas nos [avisos de terceiros](../../THIRD_PARTY_NOTICES.md).

Este é um projeto independente, sem vínculo com a Anthropic ou a OpenAI nem endosso delas. Claude e Codex são nomes de seus respectivos titulares.
