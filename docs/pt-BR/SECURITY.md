[![English](https://img.shields.io/badge/lang-en-blue)](../../SECURITY.md)

# Política de segurança

## Relate uma vulnerabilidade em particular

Use o [formulário de relato privado](https://github.com/euMts/ai-usage-visualizer/security/advisories/new) do GitHub. Não abra uma issue pública.

Informe o commit ou a versão afetada, o impacto e os passos mínimos para reproduzir. Remova credenciais e dados pessoais. Aguarde um prazo para a correção antes de publicar detalhes.

Somente a release mais recente e o commit mais recente de `main` recebem correções de segurança.

## Limites conhecidos

- O formulário web usa HTTP com autenticação Basic. Quem conseguir ler o tráfego da sua rede poderá ver o login e a chave da API. Use uma rede confiável e nunca exponha a placa à internet.
- A senha do Wi-Fi, a URL e a chave da API ficam na flash da placa sem criptografia. Quem tiver acesso físico poderá lê-las.
- A placa aceita URLs de API em HTTP simples. Prefira HTTPS, principalmente fora da rede local.
- A API de uso escuta em todas as interfaces de rede por HTTP simples e exige a chave. A chave fica em `~/.local/share/ai-usage-visualizer`, com leitura só pelo seu usuário. Para trocá-la, execute `make api-remove` e `make api`.
- A página da API de uso no navegador não pede a chave, mas só responde ao computador que a roda. Outros usuários desse computador podem ver os percentuais de uso.
- O hotspot usa WPA2 com a senha exibida na tela. Quem puder ver a tela poderá entrar nele e abrir o formulário web.
- As atualizações vêm do GitHub Releases deste repositório por HTTPS. A placa confere o certificado do servidor e a integridade do arquivo, mas o firmware não é assinado: quem puder publicar uma release aqui pode mudar o que as placas instalam.
- `.env` e `wifi.txt` contêm a senha do Wi-Fi em texto claro. Mantenha o `.env` só no seu computador e apague o `wifi.txt` do cartão após a configuração.

## Proteja suas credenciais

Dê à placa uma chave de API que só possa ler os percentuais de uso. Não informe tokens das suas contas do Claude ou da OpenAI no formulário. Revogue a chave se perder a placa e execute `python3 -m platformio run -t erase` com `PYTHONPATH=.tools` antes de repassá-la. Isso apaga o firmware e todas as configurações salvas.
