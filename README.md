# Bíblia Sagrada Offline (v0.3.0 — Edição em Português)

Aplicativo completo de estudo bíblico offline para Linux (**GTK4 / Libadwaita**), desenvolvido e personalizado por **Marcio de Arruda Fonseca** ([GitHub](https://github.com/mdlos/biblia_sagrada)).

---

## Principais Recursos

- **6 Traduções em Português (`pt_BR`) Embutidas:**
  - Almeida Corrigida e Fiel (ACF)
  - Almeida CF 1995
  - Nova Versão Internacional (NVI)
  - Tradução Brasileira (TB)
  - Almeida Século 21 (AS21)
  - Nova Tradução BibliaTodo
- **Importação Direta de Zefania XML (`*.xml`) & Suporte a Cânones Estendidos:**
  - Importação direta de arquivos **Zefania XML (`*.xml`)** e backups (`.bible` / `.zip`) pelas Preferências.
  - Suporte automático a Bíblias de **66 livros**, **73 livros** (deuterocanônicos, como a *Bíblia de Jerusalém*) e coleções de **Apócrifos e Pseudo-epígrafos** (`bNumber >= 100`).
  - **Filtragem Automática de Livros por Tradução:** A aba *Pesquisa* exibe exclusivamente os livros pertencentes à tradução selecionada, sem misturar cânones.
  - **Sincronização Instantânea (`Atualizar Agora` & `Remover`):** Limpa automaticamente o cache anterior e recarrega a leitura na nova tradução escolhida, além de permitir remover traduções indesejadas com um clique.
- **Leitura em Voz Alta Offline (Piper TTS — Voz Neural Faber):**
  - Motor neural **Piper TTS** e modelo de voz em português (`pt_BR-faber-medium`) embutidos diretamente no aplicativo.
  - Lê **apenas o trecho selecionado** na tela ou **o capítulo inteiro**, com parada instantânea ao clicar novamente no botão Play/Pause.
- **4 Plugins Integrados (100% em Português):**
  - **Dicionário Bíblico** (mais de 4.000 verbetes em português)
  - **Teste seus Conhecimentos (Quiz Bíblico)** com sistema de medalhas
  - **Linha do Tempo Bíblica** interativa
  - **Navegando por Locais Bíblicos (3D)** — exploração interativa do Templo de Salomão totalmente traduzida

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
cd bible
./instalar.sh
```

### 4. Gerar Pacotes Instaladores (`.deb` Autocontido e `.tar.xz`)
```bash
./gerar-pacotes.sh
```

---

## Créditos e Licença
- Baseado no projeto original [Holy Bible](https://gitlab.com) de **Teofanes Paz**.
- Adaptação `pt_BR`, integração Piper TTS neural, importador Zefania XML estendido, tradução 3D e empacotamento multi-distro por **Marcio de Arruda Fonseca**.
- Distribuído sob a licença **LGPL-3.0-or-later** (consulte o arquivo `COPYING`).
