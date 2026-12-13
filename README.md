# Bíblia Sagrada Offline (v0.3.0 — Edição em Português)

Aplicativo completo de estudo bíblico offline para Linux (**GTK4 / Libadwaita**), desenvolvido e personalizado por **Marcio de Arruda Fonseca** ([GitHub](https://github.com/mdlos/biblia_sagrada)).

---

## Capturas de Tela

| Modo Claro (Leitura) | Modo Escuro (Leitura) |
| :---: | :---: |
| ![Modo Claro](docs/screenshots/bible-light-mode.png) | ![Modo Escuro](docs/screenshots/bible-dark-mode.png) |

| Áudio Neural Offline (Piper TTS) | Pesquisa e Seleção de Livros |
| :---: | :---: |
| ![Áudio Neural](docs/screenshots/bible-dark-mode-audiobook.png) | ![Pesquisa Bíblica](docs/screenshots/bible-search-dark-mode.png) |

| Importação e Exportação (Zefania XML) | Teste seus Conhecimentos (Quiz Bíblico) |
| :---: | :---: |
| ![Importação e Exportação](docs/screenshots/bible-dark-mode-ie.png) | ![Quiz Bíblico](docs/screenshots/bible-dark-mode-quiz.png) |

---

## Principais Recursos

- **8 Traduções em Português (`pt_BR`) + Bíblia Hebraica (BHS) Embutidas:**
  - Almeida Corrigida e Fiel (ACF)
  - Almeida CF 1995
  - Nova Versão Internacional (NVI)
  - Tradução Brasileira (TB)
  - Almeida Século 21 (AS21)
  - Nova Tradução BibliaTodo
  - Nova Almeida Atualizada (NAA)
  - King James Atualizada (KJA)
  - Bíblia Hebraica (BHS)
- **Importação Direta de Zefania XML (`*.xml`) & Suporte a Cânones Estendidos:**
  - Importação direta de arquivos **Zefania XML (`*.xml`)** e backups (`.bible` / `.zip`) pelas Preferências.
  - Suporte automático a Bíblias de **66 livros**, **73 livros** (deuterocanônicos, como a *Bíblia de Jerusalém*) e coleções de **Apócrifos e Pseudo-epígrafos** (`bNumber >= 100`).
  - **Filtragem Automática de Livros por Tradução:** A aba *Pesquisa* exibe exclusivamente os livros pertencentes à tradução selecionada, sem misturar cânones.
  - **Sincronização Instantânea (`Atualizar Agora` & `Remover`):** Limpa automaticamente o cache anterior e recarrega a leitura na nova tradução escolhida, além de permitir remover traduções indesejadas com um clique.
- **Leitura em Voz Alta Offline (Piper TTS — Voz Neural Faber):**
  - Motor neural **Piper TTS** e modelo de voz em português (`pt_BR-faber-medium`) embutidos diretamente no aplicativo.
  - Lê **apenas o trecho selecionado** na tela ou **o capítulo inteiro**, com parada instantânea ao clicar novamente no botão Play/Pause.
  - **Troca Automática para Hebraico:** Ao selecionar a *Bíblia Hebraica (BHS)*, o leitor alterna automaticamente para a pronúncia em hebraico offline.
- **4 Plugins Integrados (100% em Português):**
  - **Dicionário Bíblico** (mais de 4.000 verbetes em português)
  - **Teste seus Conhecimentos (Quiz Bíblico)** com sistema de medalhas
  - **Linha do Tempo Bíblica** interativa expandida com **Genealogia Completa (Adão até Jesus)**, **Apóstolos de Cristo (percurso e martírio)** e **Concílios e Denominações Cristãs até os tempos atuais**
  - **Navegando por Locais Bíblicos (3D)** — exploração interativa do Templo de Salomão totalmente traduzida
- **Aba Notícias, Louvor e Bíblia Infantil:** Botões flutuantes de acesso rápido para transmissão de louvor e playlists de histórias bíblicas infantis.

---

## Como Usar a Bíblia

- **Alternar Traduções:** Acesse **Preferências (`☰` → Preferências) → Versões da Bíblia**, escolha a tradução desejada e clique em **Atualizar Agora** para limpar o cache anterior e atualizar o texto imediatamente.
- **Ouvir a Narração (Piper TTS):** Selecione qualquer trecho de versículos com o mouse e clique em **Play** na barra inferior para ouvir apenas a seleção, ou clique em **Play** sem seleção para ouvir o capítulo inteiro; clique novamente para parar na hora.
- **Pesquisar e Navegar:** Na aba **Pesquisa**, digite palavras ou expressões para buscar em toda a Bíblia ou clique diretamente em qualquer livro da tradução ativa.
- **Importar Novas Bíblias ou Backups:** Em **Preferências → Importar**, selecione arquivos **Zefania XML (`*.xml`)**, `.bible` ou `.zip` para adicionar novas versões ou restaurar suas marcações e anotações.
- **Explorar Plugins:** Abra o menu lateral para acessar o **Dicionário Bíblico**, testar seus conhecimentos no **Quiz Bíblico**, navegar pela **Linha do Tempo** ou visitar o **Templo de Salomão em 3D**.

---

## Como Instalar no Linux

### 1. Ubuntu, Debian e Derivados (Pacote `.deb` Autocontido)
O pacote `.deb` gerado pelo projeto já inclui a biblioteca **`libgda-6.0`** e o provedor **SQLite** embutidos, dispensando compilação manual ou `--force-depends`:
```bash
sudo apt install ./bible-ptbr_0.3.0_amd64.deb
```

### 2. Manjaro / Arch Linux (`PKGBUILD`)
Na raiz do projeto, compile e instale nativamente via `makepkg`:
```bash
makepkg -si
```

### 3. Instalação Automática Universal (Qualquer Distribuição Linux)
Clone o repositório e execute o script de instalação:
```bash
git clone https://github.com/mdlos/biblia_sagrada
cd biblia_sagrada
./instalar.sh
```

### 4. Gerar Pacotes Instaladores (`.deb` Autocontido e `.tar.xz`)
```bash
./gerar-pacotes.sh
```

---

## Créditos e Licença

- Baseado no projeto original: [https://gitlab.com/teofanesp12/bible](https://gitlab.com/teofanesp12/bible).
- Adaptação `pt_BR`, integração Piper TTS neural, importador Zefania XML estendido, tradução 3D e empacotamento multi-distro por **Marcio de Arruda Fonseca**.
- Distribuído sob a licença **LGPL-3.0-or-later** (consulte o arquivo `COPYING`).
