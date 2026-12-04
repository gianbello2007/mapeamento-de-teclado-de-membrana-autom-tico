# Mapeamento automático de teclado de membrana: CalcESP32S3

Teclado de membrana de calculadora (AL82MS-B-2R, clone fx-82MS) ligado direto nos GPIOs de um **ESP32-S3**, com display **JLX12832G-509** (ST7567, 128x32), funcionando como calculadora científica. O firmware descobre sozinho qual par de trilhas cada tecla fecha.

## ⚡ Web Flasher
**https://gianbello2007.github.io/mapeamento-de-teclado-de-membrana-autom-tico/**

Link alternativo (funciona mesmo antes de o Pages estar ativo, servido direto do branch `gh-pages`):
https://raw.githack.com/gianbello2007/mapeamento-de-teclado-de-membrana-autom-tico/gh-pages/index.html

Grave o firmware pelo navegador (Chrome/Edge), sem instalar nada. A mesma página tem um terminal serial para fazer o mapeamento e copiar o relatório do teclado.
O binário é compilado pelo GitHub Actions a cada push em `main` (`.github/workflows/build.yml`) e publicado, junto com a página, no branch `gh-pages`. Se o link principal der 404, abra **Settings → Pages** e escolha *Deploy from a branch → `gh-pages` / (root)*.

| | |
|---|---|
| ![Teclado](docs/fotos/teclado.jpg) | ![Membrana verso](docs/fotos/membrana-verso.jpg) |
| ![Membrana frente](docs/fotos/membrana-frente.jpg) | ![Display](docs/fotos/display-jlx12832g.jpg) |

## 1. O que as fotos mostram

**Membrana (AL82MS-B-2R, 94,5 x 63,7 mm, clone da fx-82MS)**
- É uma membrana de **dupla face**. Na frente ficam as 50 áreas hachuradas, uma por tecla. Cada área tem dois pentes intercalados, e a pílula de carbono da borracha fecha o contato entre eles. No verso passam as trilhas que vão para a fita.
- Os **pontos redondos** são vias (furos metalizados) que ligam a frente ao verso. Por isso não dá para seguir uma trilha só por um dos lados.
- A fita tem **19 condutores**. Contei pelo perfil de intensidade da imagem, e o resultado bateu em 4 alturas diferentes da fita.
- São 50 teclas: SHIFT, ALPHA, REPLAY (4 direções), MODE, ON, 4 teclas na linha 1, 6 em cada uma das linhas 2, 3 e 4, e 20 no bloco numérico.
- Com 19 vias, a membrana deve ser uma matriz de aproximadamente 8 x 7, com o ON à parte.

**Display JLX12832G-509 Ver2.1:** 128x32 pontos, controlador ST7567, SPI de 4 fios. Tem também uma ROM de fontes GT20L16 (pinos ROM-*), que não é usada aqui.

> **Por que o firmware faz o mapeamento sozinho:** nas fotos, metade de cada ligação passa por vias para o outro lado, e a perspectiva distorce as trilhas. Ler as 50 x 2 ligações "no olho" daria uma tabela com erros. O firmware testa **todos os 171 pares de vias** e descobre, tecla por tecla, quais duas vias cada uma fecha. Depois imprime a tabela completa, a matriz linha x coluna deduzida e o código C pronto. O resultado é exato.

## 2. Ligações

### Teclado: 19 vias
**Como numerar:** olhe o **verso** da membrana, o lado onde "AL82MS-B-2R" fica legível, com a fita para cima. A via 1 é a da **esquerda**.

| Via | GPIO | Via | GPIO | Via | GPIO | Via | GPIO |
|----|----|----|----|----|----|----|----|
| V1 | 1 | V6 | 7  | V11 | 12 | V16 | 17 |
| V2 | 2 | V7 | 8  | V12 | 13 | V17 | 18 |
| V3 | 4 | V8 | 9  | V13 | 14 | V18 | 21 |
| V4 | 5 | V9 | 10 | V14 | 15 | V19 | 47 |
| V5 | 6 | V10| 11 | V15 | 16 |     |    |

- Não é preciso resistor nem diodo. O firmware usa os pull-ups internos e coloca a via em dreno aberto.
- **Atenção:** a fita é colada a quente (heat-seal) e não aceita solda direto. Solde os fios **nas ilhas da placa verde original**, onde a fita está colada, e **corte as trilhas que vão para o chip** (a "bolha" preta). Também pode tirar a bateria e isolar o chip. Ele não pode ficar ligado às mesmas linhas.
- Se trocar algum GPIO, edite `KB_PINS` em `config.h`. Não use os GPIOs 0, 3, 45 e 46 (pinos de boot), 19 e 20 (USB) nem 26 a 37 (flash/PSRAM).

### Display: conector CON2
| Pino LCD | Ligar em |
|---|---|
| 1 ROM-IN, 2 ROM-OUT, 3 ROM-SCK | sem ligação |
| 4 ROM-CS | 3V3 |
| 5 LEDA | resistor de 100 Ω → GPIO 48 (backlight) |
| 6 VSS | GND |
| 7 VDD | **3V3** (veja a nota) |
| 8 SCK | GPIO 39 |
| 9 SDA | GPIO 40 |
| 10 RS | GPIO 41 |
| 11 RST | GPIO 42 |
| 12 CS | GPIO 38 |

**Nota sobre o VDD:** na foto, o regulador U3 (1117-3.3) parece **não estar soldado**, então o módulo deve funcionar direto em 3,3 V. Se o U3 estiver presente, alimente o VDD com 5 V. A lógica continua em 3,3 V.

Em algumas DevKitC-1 o LED RGB fica no GPIO 48 ou no 38. Se ele piscar, troque `LCD_BL`/`LCD_CS` em `config.h`.

## 3. Gravar o firmware
**Pelo navegador:** use o [Web Flasher](https://gianbello2007.github.io/mapeamento-de-teclado-de-membrana-autom-tico/).

**Pela Arduino IDE:**
1. Use a Arduino IDE com o core **esp32 da Espressif** (2.x ou 3.x). Não precisa de bibliotecas extras.
2. Placa: **ESP32S3 Dev Module**. Ative **USB CDC On Boot: Enabled**.
3. Abra `firmware/CalcESP32S3/CalcESP32S3.ino`, grave e abra o Monitor Serial em **115200**.

## 4. Mapeamento das teclas (2 minutos, uma vez só)
- Na primeira vez, sem mapa salvo, o mapeamento começa sozinho.
- Para refazer depois: segure **BOOT por 1 s**, use **MODE → MODE → MODE → 2**, ou envie `L` pela serial.
- O display pede uma tecla de cada vez: "Aperte: SHIFT", "Aperte: ALPHA"... Um toque curto no BOOT pula a tecla.
- O sistema avisa se aparecerem 2 pares fechados ao mesmo tempo ou se um par já pertencer a outra tecla.
- No fim, o mapa fica salvo na flash (NVS) e o **relatório completo** sai na serial:

```
Tecla           Via A (GPIO)    Via B (GPIO)
SHIFT           V03 (GPIO 4)    V12 (GPIO13)
...
--- MATRIZ DEDUZIDA: 8 linhas x 7 colunas ---
        V10    V11    V12 ...
V01  | SHIFT  ALPHA  ...
...
const uint8_t KEY_VIAS[50][2] = { {3,12}, // SHIFT ... };
```
*(os números acima são só exemplo do formato)*

Comandos da serial: `P` reimprime o relatório, `R` mostra ao vivo os pares fechados (para testar uma tecla ou um fio), `T` desenha o padrão de teste do display.

## 5. Funções da calculadora
| Tecla | Normal | SHIFT | ALPHA |
|---|---|---|---|
| x⁻¹ / nCr / Pol( / x³ | x⁻¹, nCr, Pol(x,y) | x!, nPr, Rec(r,θ), ∛ | – , – , – |
| ab/c / √ / x² / ^ / log / ln | fração, √, x², ^ | d/c, –, –, ˣ√, 10ˣ, eˣ | ln → e |
| (−) / °'" / hyp / sin / cos / tan | negativo, DMS, hyp, trig | ←DMS, sin⁻¹ cos⁻¹ tan⁻¹ | A B C D E F |
| RCL / ENG / ( / ) / , / M+ | RCL, ENG | STO, ←ENG, M− | X, Y, M |
| DEL / AC | apaga / limpa | INS / **OFF** | |
| 0 / . / EXP / Ans / = | | Rnd, Ran#, π, DRG►, % | |
| MODE | Deg/Rad/Gra → Fix/Sci/Norm → Contraste/Remapear | CLR (Mcl/Mode/All) | |

Mais detalhes do funcionamento:
- A precedência segue a fx-82MS, incluindo a multiplicação implícita (2π, 3(4), 2sin(30)). Os parênteses podem ficar abertos no fim da conta.
- O resultado tem 10 dígitos. Os modos Norm1, Norm2, Fix e Sci funcionam, e o ENG sobe ou desce o expoente de 3 em 3.
- Uma conta com ab/c responde em fração. Depois do `=`, as teclas ab/c, d/c e °'" convertem o resultado.
- Pol( guarda r em E e θ em F. Rec( guarda x em E e y em F.
- REPLAY ←/→ edita a última conta. ↑/↓ navega pelo histórico das últimas 12 contas.
- Erros: Math ERROR e Syntax ERROR. Use [AC] para cancelar ou [←][→] para ir ao ponto do erro.
- **SHIFT AC = OFF** coloca o ESP32 em deep sleep e a tecla **ON** acorda. As variáveis e o Ans são mantidos. A calculadora também desliga sozinha após 10 min sem uso.
- O **modo estatístico (SD: S-SUM, S-VAR, DT)** ainda não foi implementado.

## 6. Se o display não aparecer direito
Edite `config.h`:
- Nada aparece: ajuste o contraste em `LCD_REG_RATIO` (0x20 a 0x27) ou pelo menu MODE → Contraste.
- A imagem aparece de ponta-cabeça ou espelhada: mude `LCD_FLIP_X` e `LCD_FLIP_Y`.
- A imagem aparece só na metade de baixo: use `LCD_PAGE_OFFSET 4`.
- A imagem está deslocada para o lado: use `LCD_COL_OFFSET 4`.
- O contraste está ruim: troque `LCD_BIAS_CMD` entre 0xA2 e 0xA3.

## Arquivos
Os arquivos do firmware ficam em `firmware/CalcESP32S3/`. Também há `webflasher/` (página + manifest do ESP Web Tools), `tests/` (testes do motor de cálculo, rodam no CI) e `docs/fotos/`.

| Arquivo | Conteúdo |
|---|---|
| `CalcESP32S3.ino` | interface: teclas, menus, memória, histórico, OFF/ON |
| `config.h` | pinos e ajustes do display |
| `keypad.cpp/.h` | varredura de todos os pares, debounce, mapeamento guiado e relatório |
| `lcd.cpp/.h`, `font5x7.h` | driver do ST7567 com framebuffer e fonte com π, √, ², ⁻¹, °, ⌟ |
| `calc.cpp/.h` | motor matemático (C++ puro, testado no PC) |
| `keys.h` | lista das 50 teclas |
