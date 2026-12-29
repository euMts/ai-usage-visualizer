[![English](https://img.shields.io/badge/lang-en-blue)](../../CONTRIBUTING.md)

# Como contribuir com o AI Usage Visualizer

Ao participar, você concorda em seguir o [Código de Conduta](CODE_OF_CONDUCT.md).

## Relate bugs e sugira funcionalidades

Procure antes nas [issues existentes](https://github.com/euMts/ai-usage-visualizer/issues) e use o formulário de bug ou de funcionalidade. Tire dúvidas em [Discussions](https://github.com/euMts/ai-usage-visualizer/discussions). Você pode escrever em português ou inglês.

Relate vulnerabilidades pela [política de segurança](SECURITY.md). Não inclua chaves de API, credenciais Wi-Fi, dados de uso ou endereços de rede em issues públicas, fotos e logs.

## Envie uma alteração

1. Faça um fork do repositório e crie um branch a partir de `main`.
2. Siga o [README](README.md) para instalar as ferramentas. Mantenha a alteração focada e siga o estilo do código próximo.
3. Execute `make firmware`, `make simulator` e `make test`. Nenhum deles precisa de uma placa. O simulador funciona no macOS e no Linux, e a CI o compila nos dois.
4. Atualize os textos da interface e a documentação em inglês e português do Brasil quando eles mudarem. Se você souber só um dos idiomas, avise no pull request e peça ajuda com o outro.
5. Abra um pull request para `main` com uma descrição curta e as verificações realizadas.

Os textos da interface ficam em `src/i18n/text.h`, e cada entrada precisa dos dois idiomas para compilar. Os documentos traduzidos ficam em `docs/pt-BR/`. Escreva comentários de código e mensagens de commit em inglês.

## Teste em uma placa

Informe o modelo e a revisão exatos da placa, os controladores do display e do touch e o que você conferiu: display, cores, touch, microSD, Wi-Fi, formulário web e consulta à API. Um build com sucesso não confirma, por si só, o suporte ao hardware.

## Releases

As versões seguem o [Versionamento Semântico](https://semver.org/lang/pt-BR/). Para preparar uma release, o mantenedor:

1. Define `APP_VERSION` em `include/version.h`. A placa mostra a versão no monitor serial ao iniciar.
2. Move as entradas não lançadas para a nova versão nos dois changelogs e atualiza a tabela de hardware nos dois READMEs.
3. Testa o firmware em cada placa indicada como compatível.
4. Cria uma tag `vX.Y.Z` e uma GitHub Release. O firmware anexado identifica a placa e a versão e segue os [avisos de terceiros](../../THIRD_PARTY_NOTICES.md).
5. Define `APP_VERSION` como a próxima versão com o sufixo `-dev`.
