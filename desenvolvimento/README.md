# BOX OS — Pasta de Desenvolvimento

Esta pasta guarda a cópia de trabalho do BOX OS 2.0 para preparar a integração com o BOX CLOUD.

## Arquivo principal

- `BOX_OS_2.0_DESENVOLVIMENTO.ino`: cópia de desenvolvimento baseada em `BOX_OS_2.0_ESP32_BETA.ino`.

## Próxima etapa: BOX ACCOUNT

O menu CONFIG deverá começar com:

1. **BOX ACCOUNT** — entrar na conta BOX.
2. Demais opções de configuração já existentes.

A integração deverá permitir entrar e sair da conta BOX usando a API do BOX CLOUD, consultar o perfil e mostrar o nome do usuário. Não colocar senhas, tokens ou chaves secretas diretamente no código público do GitHub.

## Atenção à pinagem

A cópia mantém a pinagem que está no arquivo beta original:
- TFT ST7735: CS 26, DC 14, RST 27, MOSI 12, SCLK 13.
- Teclado: linhas 21, 19, 18, 5; colunas 25, 33, 32, 22.

Confirme a ligação física antes de gravar no ESP32. Esta cópia ainda não implementa o login BOX ACCOUNT; ela é a base de desenvolvimento para a próxima atualização.

Créditos: desenvolvido por Jahffer e ChatGPT (OpenAI).
