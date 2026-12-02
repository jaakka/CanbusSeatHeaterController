# CAN-väyläinen istuinlämmittimien ohjain

[English](README.md)

Arduino-ohjelma ohjaa kuljettajan ja matkustajan istuinlämmittimiä CAN-väylän kautta. Kummallekin istuimelle voi valita matalan tai korkean lämmitystehon tai sammuttaa lämmityksen.

## Ominaisuudet

- Istuimia ohjataan toisistaan riippumatta. Jos samalle istuimelle pyydetään molempia tehoja, korkea teho saa etusijan.
- Relelähdöt ovat käynnistyksessä pois päältä. Ohjain sammuttaa lämmityksen molemmilta istuimilta, kun kelvollisesta ohjausviestistä on kulunut yksi sekunti.
- Ohjain lähettää tilaviestin 100 ms välein. Viesti sisältää relelähtöjen tilat, vikabitit, syöttöjännitteen ja kummankin lämmityselementin jälkeisen jännitteen.
- Ohjain ilmoittaa ali- ja ylijännitteestä sekä aktiivisen lämmityspiirin liian matalasta mittausjännitteestä. Jänniteviat raportoidaan tilaviestissä, ja lämmityksen automaattinen katkaisu perustuu ohjausviestien aikakatkaisuun.

## Laitteisto ja käyttöönotto

Tarvitset Arduino-yhteensopivan kortin, jonka ADC tukee koodin käyttämää 10 bitin lukemaa ja 1,1 V:n sisäistä referenssiä, sekä SPI-väylään kytketyn MCP2515-CAN-moduulin, jossa on 8 MHz:n kide. Väylänopeus on 83,3 kbit/s.

| Pinni | Käyttö |
| --- | --- |
| D4 | Kuljettajan matalan tehon releohjaus |
| D5 | Kuljettajan korkean tehon releohjaus |
| D6 | Matkustajan matalan tehon releohjaus |
| D7 | Matkustajan korkean tehon releohjaus |
| D10 | MCP2515:n SPI-piirivalinta (CS) |
| A0 | Syöttöjännitteen mittaus |
| A1 | Jännitemittaus kuljettajan lämmityselementin jälkeen |
| A2 | Jännitemittaus matkustajan lämmityselementin jälkeen |

Releohjaukset ovat aktiivisia matalalla tasolla. Analogiatulot on tarkoitettu jännitejakajien kautta tehtävään mittaukseen. Koodin muuntokertoimet ovat A0:lle `186,8 / 6,8` ja A1:lle sekä A2:lle `33,8 / 6,8`.

1. Asenna Arduino IDE:hen [arduino-mcp2515-83-333-kirjasto](https://github.com/jaakka/arduino-mcp2515-83-333).
2. Avaa [CanbusSeatHeaterController.ino](CanbusSeatHeaterController.ino), valitse kortti ja portti ja lataa ohjelma kortille.
3. Avaa sarjamonitori nopeudella 115200 baud. `CAN ready` kertoo onnistuneesta CAN-alustuksesta. `CAN initialization failed` kertoo alustuksen epäonnistumisesta, jolloin ohjelma pysähtyy.

## CAN-viestit

### Ohjausviesti `0x123`

Viestissä on oltava vähintään yksi datatavu. Ensimmäisen tavun bitit 7–4 määrittävät lämmityspyynnön. Arvo 1 pyytää kyseistä tehoa, ja molempien bittien arvo 0 sammuttaa istuimen lämmityksen. Ohjauksen ylläpito edellyttää viestin lähettämistä alle sekunnin välein.

| Bitti | Lämmityspyyntö |
| --- | --- |
| 7 | Kuljettaja, matala teho |
| 6 | Kuljettaja, korkea teho |
| 5 | Matkustaja, korkea teho |
| 4 | Matkustaja, matala teho |

### Tilaviesti `0x124`

| Tavu | Sisältö |
| --- | --- |
| 0 | Relelähtöjen tilat samassa bittijärjestyksessä kuin ohjausviestissä, 1 tarkoittaa aktiivista lähtöä |
| 1 | Vikabitit |
| 2 | Syöttöjännite, 0,1 V per yksikkö |
| 3 | Jännite kuljettajan lämmityselementin jälkeen, 1 mV per yksikkö |
| 4 | Jännite matkustajan lämmityselementin jälkeen, 1 mV per yksikkö |

Jännitearvojen suurin välitettävä arvo on 25,5 V syötölle ja 255 mV kummankin istuimen mittaukselle.

| Vikabitti | Asetusehto |
| --- | --- |
| 7 | Kuljettajan matala teho aktiivinen ja istuimen mittausjännite alle 15 mV |
| 6 | Kuljettajan korkea teho aktiivinen ja istuimen mittausjännite alle 15 mV |
| 5 | Matkustajan korkea teho aktiivinen ja istuimen mittausjännite alle 15 mV |
| 4 | Matkustajan matala teho aktiivinen ja istuimen mittausjännite alle 15 mV |
| 3 | Ohjausviestien yhden sekunnin aikakatkaisu |
| 2 | Syöttöjännite alle 10,5 V |
| 1 | Syöttöjännite yli 15,5 V |
| 0 | Varaamaton |
