# LANT

Candeeiro de ambiente impresso em 3D, com luz branca e colorida, controlado com um toque na base. Monta-se e desmonta-se à mão, sem parafusos.

![Candeeiro LANT aceso sobre uma mesa de madeira](docs/fotos/lant-aceso.jpg)

Página do projeto: [português](https://pedrocandeias.github.io/lant/) e [inglês](https://pedrocandeias.github.io/lant/en.html)

## O projeto

O LANT foi desenvolvido em 2025 no Mestrado em Design e Desenvolvimento de Produto do IPCA, na unidade curricular de Ergonomia e Usabilidade. Explora duas ideias: uma luz que muda o ambiente de uma divisão e um objeto que qualquer pessoa consegue abrir e reparar.

A forma nasceu de imagens geradas por inteligência artificial, convertidas para 3D no Meshy.AI e depois redesenhadas no Fusion 360 para poderem ser impressas e montadas.

| Elemento | Função | Material |
|---|---|---|
| Abajur | Difunde a luz. As 24 nervuras dão aderência para enroscar | PLA ou PHA |
| Alongamento | Protege a eletrónica e liga a base ao abajur | PETG |
| Base | Guarda a bateria, a carga e o interruptor. Os postes seguram a fita LED | PETG |

O conjunto mede 200 mm de altura e 160 mm de diâmetro. No interior há ainda um suporte para o ESP32.

![Vista explodida do candeeiro](docs/renders/explodida.jpg)

### Testes com utilizadores

Oito pessoas avaliaram o protótipo. Todas concluíram as tarefas e a pontuação média na escala SUS foi de 94,1 em 100. Seis preferiram a "wave light". A mediana foi de 20 s para enroscar o abajur e de 18,5 s para o retirar. Ficaram por fazer uma rosca mais fácil de alinhar e mais cores.

## Estado

**O LANT foi construído e funciona.** O protótipo completo, com luz, bateria recarregável, interruptor e controlo por Bluetooth, é o da fotografia no início e foi o que as oito pessoas usaram nos testes. Os STL são os ficheiros desse protótipo.

Para publicar o projeto, parte da documentação foi refeita ou melhorada depois:

- **Esquema e placa:** o esquema do protótipo perdeu-se. O que está aqui é uma nova versão, que pode não ter os mesmos módulos. Passa nas verificações do KiCad (ERC e DRC).
- **Ponto de toque:** é uma novidade em relação ao protótipo. Inclui o ficheiro `base-toque.stl`, que é a base original com um furo.
- **Programa:** é o do protótipo, com o toque acrescentado e o branco menos intenso. Compila para o ESP32 DevKit V1 (núcleo esp32 3.2.0).
- **Modelo CAD:** recriado em FreeCAD a partir dos STL. Para imprimir, usa os STL.

A imagem de abertura é uma fotografia. As imagens das peças, da placa e do ponto de toque são renders.

## Circuito

![Diagrama de ligações](docs/circuito/ligacoes.png)

A bateria 18650 liga ao módulo de carga TP4056, com proteção e USB-C. Depois do interruptor, o conversor MT3608 eleva a tensão para 5 V, que alimenta o ESP32 e os 17 LEDs. Um 74AHCT125 converte o sinal de dados de 3,3 V para 5 V.

| Ligação | Pino |
|---|---|
| Dados da fita LED | GPIO 5 (D5), através da placa |
| Alimentação do ESP32 | VIN (5 V) e GND |
| Ponto de toque | GPIO 32 (D32), com 1 kΩ em série, sem passar pela placa |

A placa tem 46 × 42 mm e duas faces. Os módulos ligam por cabo, porque as medidas mudam entre fabricantes. O lugar da placa dentro do candeeiro não está definido: as peças originais não têm um suporte para ela.

- [Esquema em PDF](docs/circuito/esquema.pdf)
- [Lista de componentes](pcb/BOM.csv)
- [Gerbers para fabrico](pcb/fabrico/lant-gerbers.zip)

![Render da placa](docs/renders/pcb.jpg)

### Segurança

- Regula o MT3608 para 5,0 V, com um multímetro, **antes** de ligar o ESP32 e a fita.
- Confirma a polaridade da 18650. Uma bateria invertida pode destruir o módulo e incendiar-se.
- Usa uma bateria de marca conhecida e um módulo TP4056 com proteção.
- Carrega com o candeeiro desligado e sob vigilância.
- Desliga o interruptor antes de ligar o ESP32 ao computador por USB.

## Ponto de toque

![Base do candeeiro com o parafuso de toque](docs/renders/toque.jpg)

Um parafuso M3 metálico na base, ligado a um dos pinos capacitivos do ESP32, faz de botão:

| Gesto | O que faz |
|---|---|
| Toque curto, com a luz apagada | Liga em luz branca |
| Toque curto, com a luz acesa | Muda entre luz branca e "wave light" |
| Toque longo (1 segundo) | Apaga a luz |

Apagar com o toque deixa o ESP32 à espera e continua a gastar bateria. Para desligar mesmo, usa o interruptor.

**Montar o ponto:** imprime `base-toque.stl`, ou abre um furo de 3,2 mm numa base já impressa, a 13 mm do fundo e a 57,5 mm do centro da janela do interruptor, medidos sobre a parede (66° no sentido contrário ao dos ponteiros do relógio, visto de cima). Aperta o parafuso com o terminal de olhal por dentro e leva um fio curto até ao D32, com a resistência de 1 kΩ junto ao pino. Afasta-o dos fios da fita LED e confirma que o parafuso não toca na bateria.

**Afinar:** o programa mede o valor de repouso ao ligar, por isso não toques no ponto nesse momento. O monitor série (115200) mostra as leituras. Se não reagir, sobe `TOQUE_INICIO`; se disparar sozinho, desce-o.

## Programa

1. No Arduino IDE, instala o suporte para placas **esp32** (Espressif) e a biblioteca **Adafruit NeoPixel**.
2. Abre `firmware/lant/lant.ino`, escolhe a placa "DOIT ESP32 DEVKIT V1" e carrega.

É preciso um ESP32 original. Os ESP32-S2, S3 e C3 não têm Bluetooth clássico.

O candeeiro acende com luz branca. A "wave light" percorre sete paletas de cor, com 40 s cada e 3 s de transição.

O Bluetooth é opcional: depois de emparelhar com **ESP32Lamp**, o carácter `1`, enviado por qualquer terminal Bluetooth série, faz o mesmo que um toque curto. Para o retirar, põe `USAR_BLUETOOTH` a 0. Não há controlo de intensidade: o brilho do branco define-se em `WHITE_LEVEL`.

`firmware/testes/toque/` tem uma experiência anterior, com sensor de toque.

## App para Android

[`app/LANT.apk`](app/LANT.apk) muda a luz a partir do telemóvel, por Bluetooth. Não pede registo nem email.

1. **Acende o LANT.** Liga o interruptor da base e espera que a luz branca acenda.
2. **Emparelha o telemóvel.** Nas definições de Bluetooth, procura o dispositivo ESP32Lamp e emparelha-o. Só precisas de o fazer uma vez.
3. **Instala a app.** Descarrega o ficheiro e abre-o. Como a app não vem da Play Store, o Android pede-te autorização para a instalar.
4. **Liga a app ao candeeiro.** Abre a app, toca em «Connect to device» e escolhe ESP32Lamp. Se o telemóvel pedir acesso ao Bluetooth ou a dispositivos próximos, aceita.
5. **Muda a luz.** Toca em «Start mood light» para veres a luz colorida e em «End Wave» para voltares à luz branca.

A app está em inglês e menciona um cursor para regular a intensidade, mas essa função não está disponível. Se mudares a luz com um toque na base, o texto do botão da app pode ficar trocado. O botão continua a funcionar.

A app foi feita no MIT App Inventor e está assinada com uma chave própria do projeto (`CN=LANT`). Se tiveres uma versão anterior instalada, desinstala-a primeiro, porque a assinatura mudou. Para a distribuíres com a tua assinatura, usa `apksigner sign --ks a-tua-chave.p12 LANT.apk`.

## Montagem

1. Imprime as quatro peças.
2. Cola a fita LED aos dois postes da base.
3. Aperta o parafuso de toque e encaixa o suporte da bateria, o módulo de carga e o interruptor na base.
4. Faz as ligações do diagrama e encaixa o suporte com o ESP32.
5. Roda o alongamento até prender nas patilhas da base.
6. Enrosca o abajur.

![As quatro peças do candeeiro](docs/renders/pecas.jpg)

## Pastas

```
firmware/     programa do ESP32
modelos-3d/   stl (para imprimir) e cad (FreeCAD, STEP e o script que gera o modelo)
app/          app para Android
pcb/          projeto KiCad, lista de componentes e ficheiros de fabrico
docs/         fotografias, renders e circuito
pagina/       textos (JSON), modelo e script que gera index.html e en.html
```

Para mudar a página, edita `pagina/textos.*.json` e corre `python3 pagina/gerar.py`.

O modelo 3D gera-se com `freecad modelos-3d/cad/gerar_modelo.py`. As medidas principais estão no início do script. A folha "Parametros" do FCStd é só de consulta.

## Licença

© 2025-2026 Pedro Candeias. [Creative Commons Atribuição 4.0 Internacional](LICENSE) (CC BY 4.0): podes usar, alterar e partilhar, desde que indiques o autor.
