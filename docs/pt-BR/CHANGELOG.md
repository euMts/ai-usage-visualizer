[![English](https://img.shields.io/badge/lang-en-blue)](../../CHANGELOG.md)

# Changelog

Este arquivo registra as mudanças relevantes do AI Usage Visualizer.

O formato segue o [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/), e as releases usam o [Versionamento Semântico](https://semver.org/lang/pt-BR/spec/v2.0.0.html).

## [Não lançado]

## [0.4.0] - 2026-12-30

### Adicionado

- Página da API de uso no navegador, aberta só no computador que a roda.
- API de uso para Windows, iniciada pelo Agendador de Tarefas. Ainda não usada em um computador real.

## [0.3.1] - 2026-12-30

### Corrigido

- Cores invertidas na tela da ESP32-2432S028R.

## [0.3.0] - 2026-12-30

### Adicionado

- Versão do firmware na tela inicial.

## [0.2.0] - 2026-12-30

### Adicionado

- Verificação automática de versões novas, com um aviso na tela inicial que abre a página de atualização.

### Alterado

- As páginas de atualização e de hotspot trocaram de lugar nos ajustes.

## [0.1.0] - 2026-12-29

### Adicionado

- Painel com touch que mostra o uso de 5 horas e semanal do Claude Code e do OpenAI Codex.
- Firmware para a ESP32-2432S028R, com orientação, cores e limites do touch medidos em uma placa.
- Configuração do Wi-Fi pelo hotspot da placa, por USB com `.env` ou por microSD, formulário web e consulta à API.
- Páginas de ajustes para rede, hotspot, tela, rotação e dados da placa.
- Atualização do firmware por Wi-Fi a partir do GitHub Releases, iniciada na página de ajustes.
- API de uso leve para macOS e Linux, que roda em segundo plano.
- Simulador nativo para macOS e Linux com cenários de demonstração.
- Interface em inglês e português do Brasil, com o idioma escolhido salvo na placa.
- Versão do firmware no monitor serial ao iniciar.
- Documentação de contribuição, segurança e licenças nos dois idiomas.
