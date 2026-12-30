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

A CI precisa passar e as conversas da revisão precisam estar resolvidas antes do merge. Cada pull request vira um commit na `main`, então escreva o título em inglês, como uma frase no imperativo, por exemplo "Add a hotspot page".

Escreva comentários de código e mensagens de commit em inglês.

## Traduza

| Texto | Local |
| --- | --- |
| Tela, formulário web e simulador | `TEXTS` em `src/i18n/text.h` |
| Comandos do terminal | `MESSAGES` em `tools/wifi.py` e `tools/usage_api.py` |
| Documentos | Inglês na raiz e português em `docs/pt-BR/`, com o mesmo nome |

Para adicionar um texto à interface, escreva uma linha com os dois idiomas e leia-a com `tr(Text::Name)`:

```cpp
X(Restart, "Restart", "Reiniciar") \
```

- Uma entrada sem um dos idiomas não compila. `make test` encontra textos vazios, marcadores como `%s` que diferem entre os idiomas e letras que faltam nas fontes da tela.
- Comece o nome com `Form` somente quando o texto aparecer apenas no formulário web.
- Nada confere o tamanho automaticamente. Execute `make run` e veja a página alterada nos dois idiomas: o texto precisa caber na tela de 320 × 240.
- Para adicionar uma letra às fontes, execute `make simulator` uma vez para baixar a fonte original. Depois, em `src/ui/fonts`, execute `npx lv_font_conv` com as opções do cabeçalho de cada arquivo `accents_*.c`, acrescentando a letra a `--symbols` nos dois.

O projeto oferece dois idiomas hoje. Um terceiro também muda a seleção de idioma, a configuração salva e o formulário web, então abra uma sugestão de funcionalidade antes de começar.

## Teste em uma placa

Informe o modelo e a revisão exatos da placa, os controladores do display e do touch e o que você conferiu: display, cores, touch, microSD, Wi-Fi, formulário web e consulta à API. Um build com sucesso não confirma, por si só, o suporte ao hardware.

## Releases

As versões seguem o [Versionamento Semântico](https://semver.org/lang/pt-BR/). Para preparar uma release, o mantenedor:

1. Define `APP_VERSION` em `include/version.h`. A placa mostra a versão no monitor serial ao iniciar.
2. Move as entradas não lançadas para a nova versão nos dois changelogs e atualiza a tabela de hardware nos dois READMEs.
3. Testa o firmware em cada placa indicada como compatível.
4. Envia uma tag `vX.Y.Z`. A CI compila o firmware e cria um rascunho de GitHub Release com ele e as licenças exigidas pelos [avisos de terceiros](../../THIRD_PARTY_NOTICES.md). As placas só oferecem a atualização depois que o mantenedor publica o rascunho como a release mais recente.
5. Define `APP_VERSION` como a próxima versão com o sufixo `-dev`.
