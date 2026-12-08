<div align="center">

<img src="docs/images/banner-pt.png" alt="Sinkling: um Pi-hole de bolso para o M5StickC Plus" width="100%">

<br>

**Bloqueie anúncios, rastreadores e golpes em todos os aparelhos da sua rede, com um dispositivo do tamanho de um isqueiro.**

[![Hardware](https://img.shields.io/badge/hardware-M5StickC%20Plus-3DDC84?style=flat-square)](https://docs.m5stack.com/en/core/m5stickc_plus)
[![Framework](https://img.shields.io/badge/PlatformIO-Arduino%20%2F%20ESP32-F5A524?style=flat-square)](https://platformio.org)
[![Domínios bloqueados](https://img.shields.io/badge/dom%C3%ADnios%20bloqueados-540%20mil%2B-3DDC84?style=flat-square)](#como-cabem-540-mil-domínios-em-4-mb)
[![site](https://img.shields.io/badge/site-sinkling.ajdamiao.com-3DDC84?style=flat-square)](https://sinkling.ajdamiao.com)
[![Licença](https://img.shields.io/badge/licen%C3%A7a-Apache%202.0-8B9099?style=flat-square)](LICENSE)

**[Site](https://sinkling.ajdamiao.com)** · **[Instalar pelo navegador](https://sinkling.ajdamiao.com/#flash)**

[English](README.md) · **Português** · [中文](README.zh-CN.md)

</div>

---

*Sinkling é uma criaturinha que mora no seu "DNS sinkhole" (o buraco para onde vão os domínios bloqueados) e come anúncios.*

O Sinkling transforma um **M5StickC Plus** num bloqueador de anúncios por DNS para a rede toda, como o [Pi-hole](https://pi-hole.net), só que com tela, bateria e um bichinho em pixel art que come os anúncios que bloqueia. Aponte o roteador para ele e todo celular, TV, videogame e computador da casa para de carregar anúncios e rastreadores, sem instalar nada neles.

<div align="center">
<img src="docs/images/device-home-pt.png" alt="Tela inicial do Sinkling" width="560">
</div>

## Sumário

- [Recursos](#recursos)
- [Conheça seu mascote](#conheça-seu-mascote)
- [Painel web](#painel-web)
- [Como funciona](#como-funciona)
- [Início rápido](#início-rápido)
- [Guia completo de instalação](#guia-completo-de-instalação)
- [Uso no dia a dia](#uso-no-dia-a-dia)
- [Outras placas ESP32](#outras-placas-esp32)
- [Problemas comuns](#problemas-comuns)
- [Por dentro](#por-dentro)
- [Créditos e licença](#créditos-e-licença)

## Recursos

| | |
|---|---|
| **Mais de 540 mil domínios bloqueados** | Vindos de 33 listas conhecidas (StevenBlack, HaGeZi, AdGuard, firebog, Phishing Army…), as mesmas usadas no Pi-hole. |
| **Proteção para a casa toda** | Age no DNS, então vale para todo aparelho no Wi-Fi, sem app nem extensão. |
| **Um bichinho que come anúncios** | Cada instalação choca um mascote único, com nome próprio, 12 estilos, 8 humores e 6 níveis. |
| **Painel web ao vivo** | Gráficos de 24 horas e 30 dias, mais bloqueados, registro de consultas com nome dos aparelhos, estatísticas por aparelho e protegido por senha. |
| **Suas próprias regras** | Bloqueie ou libere qualquer domínio com um clique no registro, curingas (`*tracker*`), nomes DNS locais e aparelhos sem filtro. |
| **Cache de DNS** | Consultas repetidas são respondidas direto da memória, e as páginas abrem mais rápido. |
| **DNS no nível do Pi-hole** | Inspeção de CNAME (pega rastreadores escondidos atrás do endereço do próprio site), DNS por TCP, limite de consultas por aparelho e os sinais que desligam o DNS criptografado do Firefox e o Private Relay do iCloud, para esses aparelhos continuarem usando o Sinkling. |
| **Grupos e horários** | Bloqueie sites só para alguns aparelhos, o dia todo ou em certos horários (hora de dormir, de estudar). Os aparelhos são reconhecidos pelo endereço MAC, então continua funcionando quando o IP muda. |
| **English, Português, 中文** | Escolha o idioma no painel. Ele vale para o painel e para a tela do M5. |
| **Configuração guiada** | Portal de configuração com QR codes. Sem editar código nem arquivos. |
| **Botões físicos** | Pause o bloqueio com um toque, apague a tela, desligue. |
| **Pequeno e silencioso** | Roda numa placa ESP32 barata, com ~300 KB de RAM e sem ventoinha. |

## Conheça seu mascote

Na primeira vez que o Sinkling liga, um ovo aparece na tela, balança, racha e choca o seu mascote, que ganha um nome sorteado entre quase 500 nomes curtos, escolhidos para soar bem em qualquer idioma.

<div align="center">
<img src="docs/images/birth-pt.gif" alt="O mascote nascendo no primeiro boot" width="420">
&nbsp;&nbsp;
<img src="docs/images/boot-pt.gif" alt="Animação de inicialização" width="420">
<br>
<sub>À esquerda: o primeiro boot, quando o ovo choca. À direita: todos os boots depois disso.</sub>
</div>

### Humores

O mascote reage ao que acontece na sua rede em tempo real.

<div align="center">
<img src="docs/images/moods-pt.png" alt="Os oito humores" width="100%">
</div>

| Humor | Quando |
|---|---|
| **Feliz** | Tudo normal |
| **Comendo** | Acabou de bloquear um domínio (e mostra qual) |
| **Rajada** | 15 ou mais bloqueios em um minuto |
| **Subiu de nível** | Acabou de chegar a um nível novo |
| **Entediado** | Nenhuma consulta DNS há 15 minutos |
| **Dormindo** | Madrugada com a rede quieta |
| **De folga** | Bloqueio pausado |
| **Perdido** | Sem Wi-Fi |

### Níveis

| Nível | Nome | Anúncios comidos |
|---|---|---|
| 1 | Filhote | 0 |
| 2 | Comilão | 100 |
| 3 | Caçador | 1.000 |
| 4 | Guardião | 10.000 |
| 5 | Lenda | 100.000 |
| 6 | Buraco negro | 1.000.000 |

### Estilos

Escolha entre 12 corpos no painel. A mudança aparece no M5 na hora.

<div align="center">
<img src="docs/images/styles.png" alt="Os doze estilos de mascote" width="100%">
<br>
<sub>Escudo · Bolha · Robô · Gato · Urso · Coelho · Sapo · Polvo · Alien · Nuvem · Gota · TV retrô</sub>
</div>

## Painel web

Abra `http://sinkling.local` (ou o IP do M5) em qualquer aparelho da rede.

<div align="center">
<img src="docs/images/dashboard-pt.png" alt="Painel web do Sinkling" width="100%">
</div>

O painel pede uma senha. A padrão é **`sinkling`**: troque em **Ajustes → Senha**. Esqueceu? Segure **B** no M5StickC Plus (ou **BOOT** nas outras placas) por 5 segundos: o Wi-Fi e a senha voltam para a configuração inicial.

- **Painel.** Consultas e bloqueios com gráfico das últimas 24 horas ou 30 dias, tipos de consulta, de onde vieram as respostas (bloqueio, cache, local, DNS de saída), mais bloqueados, consultas recentes, dados do aparelho e o seu mascote.
- **Pausar.** Pausa o bloqueio por 5 minutos, 30 minutos, 1 hora ou até você reativar.
- **Registro.** As últimas 150 consultas. Busque por domínio, filtre por aparelho ou veja só as bloqueadas. Cada linha tem um botão **Liberar** ou **Bloquear**. Consultas bloqueadas por CNAME aparecem marcadas.
- **Aparelhos.** Consultas, bloqueios, taxa de bloqueio e endereço MAC de cada aparelho. Desligue o filtro de um aparelho (um notebook do trabalho, por exemplo) e as consultas dele nunca são bloqueadas.
- **Bloquear sites.** Digite um site ou escolha um popular (YouTube, TikTok, Instagram, Roblox…). Aplique para todos ou para um grupo de aparelhos, o dia todo ou só em certos horários.
- **Nome dos aparelhos.** Descoberto sozinho por mDNS (Apple, Linux) e NetBIOS (Windows). Para celulares e TVs que escondem o nome, clique em **dar nome**.
- **Listas.** As URLs das listas de bloqueio. Adicione as suas aqui.
- **Domínios.** Domínios bloqueados e liberados, um por linha, com `*` como curinga (`ads.*`, `*tracker*`), e registros DNS locais como `192.168.0.50 nas.casa` ou apelidos como `arquivos.casa nas.casa`.
- **Ajustes.** Nome e estilo do mascote, **Chocar de novo**, **Apagar mascote**, idioma, senha, atualização automática das listas (semanal ou mensal), backup e restauração, DNS upstream, reiniciar e zerar.

<div align="center">
<img src="docs/images/settings-pt.png" alt="Ajustes: nome, estilo do mascote e idioma" width="100%">
</div>

<details>
<summary><b>Portal de configuração (celular)</b></summary>
<br>
<div align="center"><img src="docs/images/portal-pt.png" alt="Portal de configuração do Wi-Fi" width="320"></div>
</details>

## Como funciona

Antes de carregar qualquer coisa, o celular pergunta a um **servidor DNS** o endereço de um nome como `ads.exemplo.com`. Quando o M5 é o DNS da casa:

```
Celular ──"onde fica ads.doubleclick.net?"──▶ Sinkling ──▶ está na lista? ──▶ responde 0.0.0.0 (bloqueado)
Celular ──"onde fica wikipedia.org?"────────▶ Sinkling ──▶ não está ──────▶ pergunta ao 1.1.1.1 e repassa
```

O anúncio nunca carrega, porque o aparelho recebe um endereço que não leva a lugar nenhum.

## Início rápido

**Sem instalar nada:** abra [sinkling.ajdamiao.com](https://sinkling.ajdamiao.com/#flash) no Chrome ou no Edge do computador, conecte o aparelho pela USB e clique em **Instalar o Sinkling**. Funciona no M5StickC Plus e em placas ESP32 genéricas.

Ou compile você mesmo:

```bash
git clone https://github.com/ajdamiao/sinkling.git && cd sinkling
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/pio run -t upload        # grava o firmware
./update_lists.sh                  # baixa, monta e grava as listas (~1 min)
```

Depois, no celular, entre na rede Wi-Fi **`Sinkling`**, escolha a rede da sua casa e coloque o IP que aparece no M5 como **servidor DNS** no roteador. Pronto.

## Guia completo de instalação

### O que você precisa

| Item | Observação |
|---|---|
| **M5StickC Plus** (testado na 1.1) | ESP32-PICO-D4, 4 MB de flash |
| **Cabo USB-C de dados** | Alguns cabos só carregam. Use um que transfira dados |
| **Computador** (macOS, Linux ou Windows) | Só para gravar o aparelho |
| **Python 3.9+** | Confira com `python3 --version` |
| **Acesso ao painel do roteador** | Para trocar o DNS |
| **Wi-Fi 2,4 GHz** | O ESP32 não conecta em redes só 5 GHz |

> Deixe o M5 **sempre ligado**, de preferência na tomada pelo USB. Se ele desligar com o roteador apontando para ele, os sites param de abrir.

### 1. Instale as ferramentas (só uma vez)

As ferramentas ficam num ambiente Python isolado dentro da pasta do projeto. Nada mais muda no seu computador.

**macOS / Linux**
```bash
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

**Windows (PowerShell)**
```powershell
py -m venv .venv
.venv\Scripts\pip install -r requirements.txt
```

### 2. Conecte o M5

1. Ligue o M5 no computador pelo cabo USB-C. Se ele estiver desligado, segure o botão lateral esquerdo (**PWR**) por 2 segundos.
2. Confira se a porta apareceu:
   - **macOS:** `ls /dev/cu.usbserial-*`
   - **Linux:** `ls /dev/ttyUSB*` (se der erro de permissão, rode `sudo usermod -aG dialout $USER` e faça logout e login)
   - **Windows:** Gerenciador de Dispositivos → *Portas (COM e LPT)*. Se não aparecer nada, instale o [driver FTDI VCP](https://ftdichip.com/drivers/vcp-drivers/).

### 3. Grave o firmware

```bash
.venv/bin/pio run -t upload          # Windows: .venv\Scripts\pio run -t upload
```

Na primeira vez ele baixa o compilador do ESP32 (~500 MB) e leva alguns minutos. No final aparece `[SUCCESS]`. Se ele não achar a porta, adicione `--upload-port /dev/cu.usbserial-XXXX` (ou `--upload-port COM3`).

### 4. Grave as listas de bloqueio

O computador baixa as 33 listas, junta tudo, remove repetidos e grava o resultado direto no flash do M5.

**macOS / Linux**
```bash
./update_lists.sh
```

**Windows** (troque `COM3` pela sua porta)
```powershell
.venv\Scripts\python tools\build_lists.py
.venv\Scripts\python tools\make_fs_image.py .pio\littlefs.bin
.venv\Scripts\python -m esptool --chip esp32 --port COM3 --baud 1500000 write_flash 0x180000 .pio\littlefs.bin
```

O M5 reinicia, o mascote choca e o aparelho entra no modo de configuração.

### 5. Conecte ao seu Wi-Fi

1. No celular, entre na rede Wi-Fi **`Sinkling`**. Aperte **[B]** no M5 para ver um QR code que conecta sozinho.
2. A página de configuração abre sozinha. Se não abrir, acesse **`http://192.168.4.1`**.
3. Toque na sua rede e digite a senha.
4. **Recomendado:** abra **IP fixo** e escolha um endereço fora da faixa do DHCP do roteador, por exemplo `192.168.0.5`, com gateway `192.168.0.1` e máscara `255.255.255.0`.
5. Toque em **Salvar e conectar**.

O M5 reinicia e mostra o IP dele em verde. Anote esse IP. Se a senha estiver errada, a rede `Sinkling` volta a aparecer para você tentar de novo.

### 6. Aponte o DNS do roteador para o M5

É este passo que protege todos os aparelhos da casa.

1. Abra o painel do roteador, geralmente em `http://192.168.0.1` ou `http://192.168.1.1`.
2. Procure as opções de **DHCP**, **LAN** ou **DNS**.
3. Em **DNS primário**, coloque o IP do M5. Deixe o **DNS secundário vazio**: se colocar `8.8.8.8` ali, parte dos aparelhos ignora o M5.
4. Salve e reconecte os aparelhos ao Wi-Fi.

<details>
<summary>Exemplo: Claro HGJ310 (Humax)</summary>

1. Acesse `http://192.168.0.1` e entre com o usuário e a senha da etiqueta.
2. **Menu → Rede → DNSv4**.
3. Ative **USAR ESSES SERVIDORES DNS**.
4. **DNS primário:** IP do M5. **Secundário:** vazio.
5. **APLICAR AJUSTES**.

O HGJ310 não tem reserva de IP por DHCP, então use o **IP fixo** no passo 5.

</details>

<details>
<summary>Meu roteador não deixa trocar o DNS</summary>

Coloque o IP do M5 como DNS em cada aparelho:

- **Android:** Configurações → Wi-Fi → sua rede → IP estático → DNS 1. Desative também o **DNS privado**.
- **iPhone / iPad:** Ajustes → Wi-Fi → (i) → Configurar DNS → Manual.
- **Windows:** Configurações → Rede → Wi-Fi → Propriedades → Atribuição de servidor DNS → Manual.
- **macOS:** Ajustes do Sistema → Rede → Wi-Fi → Detalhes → DNS.

</details>

### 7. Confira se está funcionando

```bash
nslookup doubleclick.net 192.168.0.5    # deve responder 0.0.0.0 (bloqueado)
nslookup wikipedia.org 192.168.0.5      # deve responder um IP real (liberado)
```

Você também pode abrir o [teste de bloqueio do d3ward](https://d3ward.github.io/toolz/adblock) no celular e ver o contador do M5 subir.

## Uso no dia a dia

### Botões

| Botão | Ação |
|---|---|
| **[A]** (botão grande da frente) | Pausar / retomar o bloqueio |
| **[A]** segurado por 5 s | Reiniciar |
| **[B]** (lateral direito) | Próxima tela |
| **[B]** segurado por 5 s | Esquecer o Wi-Fi e voltar à configuração |
| **[PWR]** (lateral esquerdo), um toque | Apaga / acende a tela |
| **[PWR]** segurado por ~2 s | Desliga. Aperte de novo para ligar |

### Telas

1. **Mascote:** nome, humor, anúncios comidos e nível.
2. **Painel:** status, bloqueados, taxa de bloqueio e último domínio bloqueado.
3. **Recentes:** os cinco últimos domínios bloqueados.
4. **Rede:** IP para usar como DNS, sinal do Wi-Fi, upstream, memória e tempo ligado.
5. **Botões:** guia rápido.
6. **Créditos:** QR code para o projeto.

### Mantendo as listas atualizadas

As listas mudam toda semana. Uma vez por mês, com o M5 no USB, rode `./update_lists.sh` de novo. Antes, ele lê do aparelho suas regras, registros locais, nomes dos aparelhos e URLs das listas, e mantém tudo. As listas que você adicionou no painel entram junto. As primeiras têm prioridade se o flash encher.

Sem computador, use **Salvar e baixar no M5** na aba **Listas**, ou ligue **Ajustes → Atualização automática das listas**. Os dois baixam no próprio aparelho, o que é mais lento e cabe menos domínios.

## Outras placas ESP32

O Sinkling foi feito para o M5StickC Plus, e ele continua sendo o alvo principal. Mas também roda em **qualquer ESP32 com 4 MB de flash** (DevKit, WROOM, WROVER…), sem tela:

| | M5StickC Plus | ESP32 genérico |
|---|---|---|
| Bloqueio, 540 mil+ domínios | sim | sim |
| Painel web, portal de configuração | sim | sim |
| Mascote | na tela e no painel | no painel |
| Botões | A, B, PWR | BOOT: toque pausa, segurar 5 s esquece o Wi-Fi |
| Status | tela | LED: piscando devagar = configuração, aceso = bloqueando (pisca a cada bloqueio), apagado = pausado |

Instale pelo [site](https://sinkling.ajdamiao.com) (escolha **ESP32 genérico**) ou compile você mesmo:

```bash
.venv/bin/pio run -e esp32-generic -t upload
./update_lists.sh
```

O LED usa o GPIO 2 por padrão. Mude em `src/core/config.h` ou com `-DSTATUS_LED_PIN=<pino>` (`-1` desliga). Placas com tela própria precisariam de um novo par `ui/` e `device/` para aquele hardware.

## Problemas comuns

| Problema | Solução |
|---|---|
| **Os sites pararam de abrir** | O M5 desligou ou mudou de IP. Tire o DNS personalizado do roteador, depois ligue o M5 ou ajuste o IP |
| **A porta USB não aparece** | Use um cabo de dados. No Windows, instale o driver FTDI |
| **Todos os aparelhos ainda mostram anúncios** | O roteador também está entregando o DNS IPv6 do provedor. Veja [IPv6 e anúncios aparecendo](#ipv6-e-anúncios-aparecendo) |
| **Um aparelho ainda mostra anúncios** | Desative o *DNS privado* do Android e o *DNS seguro* do navegador |
| **Um site ou app parou de funcionar** | Ache o domínio na aba **Registro** e clique em **Liberar** |
| **O M5 não conecta no Wi-Fi** | Use uma rede 2,4 GHz e confira a senha |
| **Os anúncios do YouTube / Instagram continuam** | É um limite de todo bloqueador por DNS, Pi-hole incluído: esses anúncios vêm dos mesmos servidores que os vídeos |
| **Quero ver o log do aparelho** | `.venv/bin/pio device monitor` |

### IPv6 e anúncios aparecendo

O Sinkling responde DNS pelo IPv4. Muitos roteadores (incluindo a maioria dos roteadores de operadora) também anunciam pelo IPv6 os servidores de DNS do provedor, e celulares e computadores dão preferência a eles. Aí as consultas passam por fora do Sinkling e os anúncios carregam normalmente.

Para conferir no Mac, rode `scutil --dns | grep nameserver`. Se aparecerem endereços IPv6 antes do IP do Sinkling, o problema é esse.

Resolva no roteador, nas configurações de IPv6 / LAN IPv6:

1. Desative o anúncio de DNS pelo IPv6 (costuma se chamar *DHCPv6 DNS*, *RDNSS* ou *servidor DNS IPv6*), ou deixe em manual e vazio.
2. Se o roteador não tiver essa opção, desligue o IPv6 na rede interna (LAN).

Depois, reconecte cada aparelho ao Wi-Fi.

Não é preciso dar um endereço IPv6 ao Sinkling: as consultas feitas a ele pelo IPv4 continuam devolvendo endereços IPv6, então os sites em IPv6 seguem funcionando. Domínios bloqueados recebem `0.0.0.0` e `::`.

## Por dentro

<details>
<summary id="como-cabem-540-mil-domínios-em-4-mb"><b>Como cabem 540 mil domínios em 4 MB</b></summary>

- Cada domínio vira um **hash FNV-1a de 64 bits**. 6 bits escolhem um de **64 baldes** (`/bl/00` … `/bl/3f` no LittleFS) e 32 bits são gravados **ordenados** no balde, cerca de 4 bytes por domínio.
- A busca é **binária direto no flash**. A lista nunca vai para a RAM, porque o ESP32 tem só ~300 KB e nenhuma PSRAM.
- O bloqueio é **por sufixo**: se `ads.com` está na lista, `x.y.ads.com` também é bloqueado. O `build_lists.py` remove subdomínios redundantes antes de gravar, e assim cabem mais listas.
- Resultados recentes ficam num **cache** de 256 entradas.
- O servidor DNS roda numa **task própria** no núcleo 0 e repassa as consultas liberadas ao upstream com IDs aleatórios.

</details>

<details>
<summary><b>Estrutura do projeto</b></summary>

```
src/
  main.cpp               sequência de boot e loop principal
  core/                  estado e ações do app, ajustes (config.h), estatísticas, idioma, utilitários
  dns/                   servidor DNS (porta 53), busca na blocklist e download no próprio M5, listas padrão
  net/                   Wi-Fi e portal de configuração, servidor web e API JSON, nome dos aparelhos
  pet/                   o mascote: nomes, níveis, humores
  device/                a placa: m5stick/ (botões, energia AXP192) e generic/ (botão BOOT, LED)
  ui/                    a tela: m5/ (desenho, sprites, animações, páginas) e headless/ (sem tela)
web/                     painel, portal de configuração, estilos e traduções (HTML/CSS/JS)
  partials/              trechos compartilhados, incluídos com <!--#include partials/NOME.html-->
tools/
  embed_web.py           embute o web/ no firmware (roda a cada build)
  build_lists.py         monta a blocklist no computador
  make_fs_image.py       gera a imagem LittleFS
  demo_server.py         roda o painel localmente com dados de demonstração
  readme_assets.py       gera as imagens deste README
update_lists.sh          baixa + monta + grava as listas
.github/workflows/       compila o firmware a cada push
```

</details>

<details>
<summary><b>Mexendo no painel sem o aparelho</b></summary>

```bash
python3 tools/demo_server.py 8053 pt     # http://localhost:8053  (portal em /setup)
```

As páginas ficam em `web/` como arquivos HTML, CSS e JS comuns. Edite lá: antes de cada build do PlatformIO, o `tools/embed_web.py` resolve as diretivas `<!--#include partials/NOME.html-->` e gera o `src/net/web_assets.h` (gerado, fora do git, nunca edite à mão); você também pode rodar `python3 tools/embed_web.py` direto. O servidor de demonstração lê `web/` com o mesmo código, então você vê exatamente o que o firmware serve, e basta recarregar a página para ver suas mudanças. Use `.venv/bin/python tools/readme_assets.py` para gerar de novo as imagens do aparelho em `docs/images`.

</details>

<details>
<summary><b>Sobre os idiomas</b></summary>

O painel está em inglês, português e chinês. A tela do M5 tem inglês e português. O flash não tem espaço para uma fonte chinesa, então a tela mostra inglês quando 中文 está selecionado.

</details>

## Créditos e licença

O **Sinkling** foi criado e é mantido por **[@ajdamiao](https://github.com/ajdamiao)**.

Distribuído sob a **[Licença Apache 2.0](LICENSE)**. Você pode usar, modificar e distribuir, inclusive comercialmente, desde que mantenha o arquivo [`NOTICE`](NOTICE) e os créditos ao autor.

As listas de bloqueio **não** estão neste repositório. Elas são baixadas das fontes originais e pertencem aos seus autores: [StevenBlack](https://github.com/StevenBlack/hosts), [HaGeZi](https://github.com/hagezi/dns-blocklists), [firebog](https://firebog.net), [AdAway](https://adaway.org), [Phishing Army](https://phishing.army) e outros.

<div align="center"><br><sub>Feito com um ESP32 minúsculo e muitos anúncios bloqueados.</sub></div>
