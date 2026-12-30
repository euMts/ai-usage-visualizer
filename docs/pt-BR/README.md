# AI Usage Visualizer

[![English](https://img.shields.io/badge/lang-en-blue)](../../README.md)
[![Português](https://img.shields.io/badge/lang-pt--BR-green)](README.md)
[![CI](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml/badge.svg)](https://github.com/euMts/ai-usage-visualizer/actions/workflows/ci.yml)
[![Licença: MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-yellow)](../../LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)](../../platformio.ini)
[![LVGL 8.3](https://img.shields.io/badge/LVGL-8.3-blue)](https://github.com/lvgl/lvgl/tree/v8.3.11)

Um painel open-source com ESP32 e tela sensível ao toque para acompanhar o uso do Claude Code e do OpenAI Codex em tempo real, feito com LVGL e com simulador nativo para macOS e Linux.

Ele mantém o uso de 5 horas e semanal das duas ferramentas visível em uma tela pequena, fora do editor e do terminal.

![Placa ESP32-2432S028R mostrando o uso do Claude Code e do OpenAI Codex](../images/board.jpg)

*O painel em uma ESP32-2432S028R, com valores de exemplo.*

![Painel com uso simulado do Claude Code e do OpenAI Codex](../images/dashboard-pt-BR.png)

*Imagem gerada pelo código da interface com dados simulados. Não é a foto de uma placa.*

> [!IMPORTANT]
> A placa lê o consumo de uma API HTTP na sua rede. Use a [incluída aqui](#api-de-uso), que roda em segundo plano no macOS, no Linux ou no Windows, ou crie a sua a partir do [contrato da API](#contrato-da-api).

## Situação

| Área | Estado |
| --- | --- |
| Painel, cenários de demonstração e simulador para macOS e Linux | Implementado |
| Wi-Fi por hotspot, USB ou microSD, formulário web e consulta à API | Implementado. USB e formulário web conferidos em uma placa |
| API de uso para macOS, Linux e Windows | Implementado. Usada no Ubuntu 26.04. No macOS, só os testes automatizados rodam, na CI. A versão para Windows ainda não foi usada em um computador real |
| Interface em inglês e português do Brasil | Implementado |
| Páginas de ajustes com brilho, rotação e dados da placa | Implementado. Usado em uma placa |
| Atualização por Wi-Fi | Implementada. A verificação, uma atualização completa e a volta à versão anterior foram testadas em uma placa |
| Firmware compilado no GitHub Releases | A partir da versão 0.1.0, para a placa abaixo |

## Hardware

| Placa | Display e touch | Estado |
| --- | --- | --- |
| ESP32-2432S028R (Cheap Yellow Display) | ILI9341 320 × 240, XPT2046 | O firmware inicia e se conecta ao Wi-Fi. Cores conferidas em uma placa. Falta conferir os quatro cantos do touch. |

As placas vendidas com esse nome têm revisões diferentes. Confira a sua antes de gravar. Para outra revisão, ajuste o controlador do display e os pinos em `platformio.ini`. O arquivo `src/platform/cyd.cpp` define a orientação, a ordem e a inversão das cores e a gama para um painel nativamente horizontal. Se a imagem aparecer de cabeça para baixo, use **Girar** nos ajustes.

| Dispositivo | Pinos GPIO |
| --- | --- |
| TFT no HSPI | SCLK 14, MOSI 13, MISO 12, CS 15, DC 2, iluminação 21 |
| microSD no VSPI, durante a inicialização | SCLK 18, MOSI 23, MISO 19, CS 5 |
| XPT2046 no VSPI | SCLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 |

Na primeira execução, confira a iluminação, a orientação, as cores e os quatro cantos do touch. Os limites do touch em `readTouch`, no mesmo arquivo, foram medidos em uma placa.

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
| `make wifi` | Envia o nome e a senha do Wi-Fi por USB, a partir do `.env` se ele existir |
| `make monitor` | Abre o monitor serial em 115200 baud |
| `make api` | Instala a API de uso e a inicia em segundo plano |
| `make api-remove` | Encerra a API de uso e apaga a chave e os dados dela |
| `make test` | Testa as ferramentas e as traduções |

Com mais de uma porta serial, informe qual usar. No Linux, costuma ser `/dev/ttyUSB0`:

```bash
make upload PLATFORMIO_UPLOAD_PORT=/dev/cu.usbserial-XXXX
make wifi PORT=/dev/cu.usbserial-XXXX
make monitor PLATFORMIO_MONITOR_PORT=/dev/cu.usbserial-XXXX
```

Feche o monitor serial antes de gravar ou executar `make wifi`. O aviso do TFT_eSPI sobre `TOUCH_CS` é esperado porque o controlador de touch tem um driver próprio.

O simulador mostra **SIMULADO** e percorre três cenários locais com o botão de atualizar. As páginas de ajustes mostram dados de rede de exemplo. Ele não consulta a API.

## API de uso

`make api` inicia um pequeno servidor, que também inicia quando você entra na sessão, com systemd no Linux, launchd no macOS e Agendador de Tarefas no Windows. Ele precisa apenas do Python 3.9 ou posterior e do [Codex](https://developers.openai.com/codex) com a conta conectada. Os tokens das suas contas nunca são lidos.

1. Execute `make api`. O comando mostra a URL e a chave para o [formulário web da placa](#api). Execute-o de novo se mover esta pasta ou atualizar o Node.js.
2. Faça o Claude Code enviar os limites de uso à API. Adicione o bloco `statusLine` exibido dentro das chaves externas do `~/.claude/settings.json`, ou do `settings.json` em `CLAUDE_CONFIG_DIR`, se você a definiu. O comando não mostra nada sozinho. Para manter a sua statusline atual, coloque o comando dela depois de `statusline`, como neste exemplo:

   ```json
   "statusLine": {
     "type": "command",
     "command": "python3 /caminho/para/ai-usage-visualizer/tools/usage_api.py statusline ~/.claude/statusline.sh"
   }
   ```

3. Envie uma mensagem no Claude Code. Até a primeira leitura, a API responde com HTTP 503 e a placa mostra **Offline**.
4. Libere a porta TCP 8765 na rede local se houver um firewall ativo. Com o ufw, use a faixa da sua rede: `sudo ufw allow from 192.168.1.0/24 to any port 8765 proto tcp`. No macOS, permita o Python se o sistema perguntar. Para o Windows, veja [abaixo](#windows).

| Ferramenta | Origem | Atualização |
| --- | --- | --- |
| Claude Code | [Dados da statusline](https://code.claude.com/docs/en/statusline), enviados só a assinantes do Claude.ai | Enquanto você usa o Claude Code neste computador |
| Codex | `codex app-server` | Quando a placa ou a página no navegador pede, no máximo a cada 5 minutos |

### Windows

Só a API de uso funciona no Windows. Ela não precisa do Make nem de `make setup`. No PowerShell, dentro da pasta do projeto, use estes comandos no lugar de `make api` e `make api-remove`:

```powershell
python tools/usage_api.py install
python tools/usage_api.py remove
```

- O bloco `statusLine` funciona com o Git Bash e o PowerShell. Se a sua statusline atual for um script Bash, coloque `bash` antes dele: `statusline bash ~/.claude/statusline.sh`.
- Para a placa alcançar a API, defina a sua rede como privada e execute isto no PowerShell como administrador:

  ```powershell
  New-NetFirewallRule -DisplayName "AI Usage Visualizer" -Direction Inbound -Protocol TCP -LocalPort 8765 -RemoteAddress LocalSubnet -Profile Private -Action Allow
  ```

  Se o Windows já perguntou sobre o Python e você recusou, apague também as regras de bloqueio que ele criou para o Python, porque elas têm prioridade.

### Página no navegador

Com a API rodando, abra `http://localhost:8765` no mesmo computador. A página mostra o uso das duas ferramentas, quando cada janela reinicia e o horário de cada leitura, em português ou inglês. Ela se atualiza a cada 30 segundos enquanto a aba está visível.

![Página no navegador com o uso do Claude Code e do OpenAI Codex](../images/browser-pt-BR.png)

*A página no navegador, com valores de exemplo.*

Ela não pede a chave porque só abre no computador que roda a API. Outros aparelhos da rede recebem HTTP 401.

### Leituras

Uma janela que já reiniciou, ou que a ferramenta não informa, aparece como 0% na placa. O horário na tela é o da leitura mais antiga entre as duas. Reserve um endereço fixo para o computador no roteador, porque a placa guarda a URL.

## Configuração da placa

### Wi-Fi

Use uma rede de 2,4 GHz. O nome aceita até 32 bytes, e a senha, de 8 a 64 bytes. Deixe a senha vazia para uma rede aberta.

- **Hotspot.** Sem uma rede salva, ou após cerca de 30 segundos sem conseguir se conectar, a placa cria a própria rede. Entre nela com o nome e a senha da tela, abra `http://192.168.4.1` e informe o seu Wi-Fi. A página **Hotspot** dos ajustes também liga e desliga essa rede.
- **USB.** Copie `.env.example` para `.env`, preencha-o e execute `make wifi`. Sem o `.env`, o comando pede os dados. O Git ignora o `.env`, e o firmware não o inclui.
- **microSD.** Em um cartão FAT32, crie `wifi.txt` em UTF-8 sem BOM, com o nome da rede na primeira linha e a senha na segunda. Insira o cartão com a placa desligada e ligue-a. A placa só lê o arquivo quando não há Wi-Fi salvo. Depois, apague o arquivo, pois ele contém a senha em texto claro.

### API

1. Depois de conectar, a placa mostra um endereço, o usuário `admin` e uma senha que muda a cada reinicialização. Toque em **Ajustes** para vê-los novamente. O hotspot usa a mesma senha.
2. Abra o endereço em um aparelho na mesma rede.
3. Informe a URL completa e a chave da API e selecione **Salvar e consultar**. Para manter a chave salva, deixe o campo vazio sem mudar a URL.

O formulário usa HTTP com autenticação Basic, então a chave passa pela rede em texto claro. Use-o somente em uma rede confiável. A placa guarda os dados do Wi-Fi, a URL e a chave na flash, sem criptografia. Consulte a [política de segurança](SECURITY.md).

### Ajustes

**Ajustes** abre a primeira página, e o botão do meio leva à seguinte. O número abaixo do título mostra onde você está, como **Página 1/5**.

| Página | Conteúdo |
| --- | --- |
| Rede | Endereço, usuário e senha do formulário web, situação da chave da API e estado da conexão |
| Atualizar | Versões instalada e mais recente e o botão que verifica e instala |
| Tela | Brilho e tempo para apagar a tela, que por padrão é nunca |
| Opções | Girar a tela, acendê-la quando algum uso chegar a 85% e idioma |
| Placa | Versão, tempo ligada, memória livre, autor, repositório e reinício |
| Hotspot | Wi-Fi da própria placa: botão, nome, senha e endereço |

A placa salva essas escolhas, exceto o botão do hotspot. Reiniciar e instalar pedem um segundo toque.

### Atualização por Wi-Fi

Na página **Atualizar**, toque em **Verificar**. Se houver uma [release](https://github.com/euMts/ai-usage-visualizer/releases) mais nova, toque em **Instalar** e depois em **Confirmar**. A placa nunca se atualiza sozinha.

Ela procura uma versão nova um minuto depois de ligar e a cada 12 horas, ou uma hora após uma falha. Quando há uma, a tela inicial mostra **Nova versão** ao lado de **Ajustes**, que abre essa página. A verificação só acessa a página pública da release mais recente e não envia dados de uso.

O download vai para uma área reserva da flash, então uma falha mantém a versão atual. Depois de reiniciar, deixe a placa ligada por 30 segundos: se a versão nova travar ou ficar sem energia antes disso, a placa volta à anterior.

Uma placa gravada antes desse recurso precisa de um `make upload` por USB, porque a atualização usa uma nova divisão da flash.

### Idioma

Toque em **EN** ou **PT** na página **Opções** dos ajustes (**Options** em inglês), ou escolha o idioma no formulário web. A placa salva a escolha e começa em inglês por padrão.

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
| `tools/` | API de uso, a página dela no navegador e testes, script de configuração do Wi-Fi e dependências Python |

O código usa C++, o framework Arduino para ESP32, LVGL, TFT_eSPI e XPT2046_Touchscreen. As versões estão fixadas em `platformio.ini`, `CMakeLists.txt` e `tools/requirements.txt`.

## Contribuições

Leia o [guia de contribuição](CONTRIBUTING.md) e o [Código de Conduta](CODE_OF_CONDUCT.md). Relatos de testes em placas físicas são especialmente úteis. As mudanças estão no [changelog](CHANGELOG.md).

## Apoie o projeto

Você pode apoiar o desenvolvimento pelo [Buy Me a Coffee](https://www.buymeacoffee.com/euMts).

## Licença

O código está disponível sob a [Licença MIT](../../LICENSE). As dependências e fontes mantêm suas próprias licenças, listadas nos [avisos de terceiros](../../THIRD_PARTY_NOTICES.md).

Este é um projeto independente, sem vínculo com a Anthropic ou a OpenAI nem endosso delas. Claude e Codex são nomes de seus respectivos titulares.
