# 🟦 BOX OS

<p align="center">
  <strong>Um sistema operacional embarcado, feito para explorar, criar e evoluir.</strong><br>
  <em>Projeto criado por Jahffer Luz com apoio do ChatGPT.</em>
</p>

<p align="center">
  <img alt="Status" src="https://img.shields.io/badge/status-em%20evolu%C3%A7%C3%A3o-00bcd4?style=for-the-badge">
  <img alt="Plataforma" src="https://img.shields.io/badge/plataforma-ESP32-00979D?style=for-the-badge&logo=espressif">
  <img alt="Interface" src="https://img.shields.io/badge/interface-TFT%201.8%E2%80%9D-7c4dff?style=for-the-badge">
  <img alt="Linguagem" src="https://img.shields.io/badge/linguagem-C%2B%2B-00599C?style=for-the-badge&logo=cplusplus">
</p>

---

## 🚀 Sobre o projeto

O **BOX OS** é um sistema embarcado desenvolvido para ESP32, com interface gráfica própria, navegação por teclado matricial e módulos que ampliam as funções do dispositivo.

O projeto começou como uma experiência com Arduino e foi crescendo até se transformar em um sistema com identidade visual, aplicativos, jogos e planos para uma loja conectada.

## 📥 Versões públicas

### BOX OS 2.0 — ESP32 (Beta)

A versão mais recente disponibilizada neste repositório para testes com ESP32.

- [Abrir código BOX_OS_2.0_ESP32_BETA.ino](BOX_OS_2.0_ESP32_BETA.ino)
- [Ver histórico de desenvolvimento](Desenvolvimento/BOX%20CORE%202.0/BOX_OS_2.0_STORE_GAMES.ino)

> **Atenção:** esta publicação é uma versão beta. Alguns recursos, como a instalação real de aplicativos/jogos pela nuvem e a execução completa dos jogos, ainda precisam ser finalizados e testados no hardware. Faça backup do firmware atual antes de gravar.

### BOX OS 1.6 — Arduino Uno

Versão anterior, mantida para consulta e compatibilidade com o hardware antigo: [BOX_1.6 Keyboard-update.ino](BOX_1.6%20Keyboard-update.ino).

---

## 🖥️ O sistema

| Área | O que oferece |
|---|---|
| 🗂️ **BOX FILES** | Gerenciamento de arquivos locais |
| 🔔 **Notificações** | Central de notificações |
| 🎨 **BOX THEMES** | Temas e personalização visual |
| 🎮 **GAME CENTER** | Área dedicada aos jogos |
| 📊 **SYSTEM INFO** | Informações do sistema |
| 🛍️ **BOX STORE** | Catálogo de aplicativos e jogos |
| ⚙️ **CONTROL CENTER** | Configurações e controles |
| 🌐 **BOX BROWSER** | Navegação web em modo texto |

> A disponibilidade e o nível de funcionamento de cada módulo podem variar conforme a versão do firmware.

## 🎮 Jogos planejados para o BOX

- 🐍 Snake
- 🏓 Pong
- 🏃 Run
- 👾 Space Invaders

## 🔌 Hardware

- **Placa principal:** ESP32
- **Tela:** TFT SPI ST7735 de 1,8 polegada
- **Controles:** teclado matricial 4×4
- **Armazenamento:** LittleFS e recursos disponíveis na placa

## ☁️ BOX OS Cloud — próximo passo

A próxima etapa é evoluir a BOX STORE para buscar um catálogo online e permitir baixar conteúdos pela rede.

A infraestrutura ainda está em desenvolvimento. A ideia é usar recursos do GitHub para hospedar o catálogo e os arquivos, sem depender inicialmente de um servidor próprio.

## 🧭 Evolução do projeto

| Versão / etapa | Foco |
|---|---|
| BOX OS 1.x | Experimentos e primeiras interfaces |
| BOX OS 2.0 | Nova base para ESP32, interface gráfica e módulos |
| BOX OS 2.2 | Próxima grande atualização planejada |
| BOX OS Cloud | Loja conectada e downloads online em planejamento |

## 👥 Créditos

- **Jahffer Luz** — criador do projeto, direção e desenvolvimento.
- **ChatGPT (OpenAI)** — apoio técnico, ideias, documentação e colaboração no desenvolvimento.

---

<p align="center">
  <strong>BOX OS</strong><br>
  <em>Pequeno no tamanho. Gigante nas ideias. 💙</em>
</p>
