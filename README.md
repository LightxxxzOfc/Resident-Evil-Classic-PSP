# 🦇 Castlevania Advance Collection — PSP Edition (v1.0.0)

**Plataforma:** `PSP 1000 | 2000 | 3000 | Go | PPSSPP` • **Versão:** `1.0.0` • **Distribuição:** `100% Gratuita (Fã para Fã)`


Uma coletânea nativa de código aberto feita em **C (PSPSDK)** que reúne a trilogia clássica de **Game Boy Advance** no **PlayStation Portable**, com interface estilo coletânea oficial, sistema de conquistas em tempo real e HUD dinâmico integrado à memória dos jogos.

---

## ⚠️ AVISO IMPORTANTE — PROJETO GRATUITO & OPEN SOURCE (NÃO COMPRE!)

> **Este projeto foi desenvolvido 100% de fã para fã, totalmente gratuito e de código aberto.**  
> Se você vir qualquer pessoa, loja, perfil ou grupo **vendendo** este port ou cobrando pelo acesso a ele, **DENUNCIE IMEDIATAMENTE!** Este software é gratuito e jamais deve ser comercializado.

---

## 🎮 Jogos Suportados

1. **Castlevania: Circle of the Moon**
2. **Castlevania: Harmony of Dissonance**
3. **Castlevania: Aria of Sorrow**

---

## ⚙️ Núcleo & Arquitetura Técnica

* **Núcleo Emulador:** `libretro/TempGBA-libretro` compilado estaticamente (`STATIC_LINKING=1`) para a arquitetura MIPS Allegrex do PSP.
* **Otimizações de Desempenho & Estabilidade:**
  * Boost automático de clock para **333 MHz** (`scePowerSetClockFrequency(333, 333, 166)`).
  * Caches de tradução JIT calibrados (`4 MB` ROM / `512 KB` RAM) para rodar com folga tanto nos **32 MB do PSP-1000** quanto nos **64 MB dos PSP-2000, 3000 e PSP Go**.
  * Renderização direta de textura na VRAM (`GU_PSM_5551`) com filtro **Nearest Neighbor (`GU_NEAREST`)** em passe único para pixel-art nítido a **60 FPS**.
  * Reamostragem de áudio com filtro passa-baixa para som limpo e sem estalos.

---

## ✨ Adições e Melhorias Exclusivas

* **Menu Carrossel Nativo & Tela Título Animada:** Interface fluida construída diretamente sobre a `sceGu` com trilha sonora de fundo (`BGM`), artes dedicadas e seleção rápida entre os três títulos.
* **Sistema de Troféus em Tempo Real:** Conquistas desbloqueadas ao vivo durante a gameplay lendo o progresso direto da RAM do GBA, com notificação pop-up na tela, data/hora registradas via RTC do PSP (`sceRtc`) e galeria dedicada no menu.
* **HUD Inteligente de Drops (Aria of Sorrow & Circle of the Moon):**
  * **Aria of Sorrow:** Ao derrotar um inimigo cuja alma você ainda não possui, exibe a cor da alma + `???`; após obter a alma, passa a exibir o nome e a quantidade acumulada em tempo real.
  * **Circle of the Moon:** Exibe no canto da tela qual **Carta DSS** o inimigo derrotado pode dropar enquanto você ainda não a obteve.
* **Saves Nativos do Sistema PSP:** Integração com o diálogo oficial de salvamento do console (`sceUtilitySavedata`), além de suporte a Save States.
* **Identidade Visual no XMB:** Ícone (`ICON0.PNG` 144x80) e plano de fundo (`PIC1.PNG` 480x272) oficiais embutidos diretamente no `EBOOT.PBP`.

---

## 🕹️ Controles no PSP

| Botão PSP | Função no Jogo |
| :--- | :--- |
| **Direcional / Analógico** | Movimentação |
| **× (Cruz)** | Botão **A** (Pular) |
| **○ (Círculo)** | Botão **B** (Atacar) |
| **L / R** | Gatilhos **L / R** (Habilidades / Dash) |
| **START / SELECT** | Start / Select (Mapa / Menu do jogo) |
| **START + SELECT** | Abre o menu de pausa perguntando se deseja voltar ao **Menu Carrossel** |

---

## 📦 Como Instalar (PSP Real e PPSSPP)

1. Baixe o pacote **`Castlevania_Advance_Collection_PSP_v1.0.0.zip`** na aba **Releases** ao lado e extraia a pasta **`CastlevaniaAdv`** para dentro de:
   ```text
   ms0:/PSP/GAME/CastlevaniaAdv/
   ```
   *(No **PSP Go**, utilize `ef0:/PSP/GAME/CastlevaniaAdv/`).*
2. **Opcional — BIOS original do GBA:** O port já conta com uma **BIOS open-source embutida** no `EBOOT.PBP`, então funciona direto sem precisar adicionar nada. Caso queira ver a animação clássica de boot do GBA, basta colocar a BIOS original (`16 KB`) renomeada como **`gba_bios.bin`** dentro de `roms`:
   ```text
   PSP/GAME/CastlevaniaAdv/roms/gba_bios.bin
   ```
3. Abra o jogo normalmente pelo menu **Jogo > Memory Stick** no seu PSP (CFW 6.60 / 6.61 PRO, ARK-4, LME ou ME) ou no **PPSSPP**.

---

## 🚧 Status da Versão (v1.0.0)

Esta é a **primeira versão pública estável (`v1.0.0`)**. Embora os três jogos tenham sido testados e estejam jogáveis do início ao fim, **bugs (pequenos ou grandes) ainda podem ocorrer** dependendo do modelo do console ou firmware. Caso encontre algum problema, abra uma *Issue* detalhando o ocorrido.
