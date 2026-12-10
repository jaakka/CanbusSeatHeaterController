# CAN-väyläinen istuinlämmittimien ohjain

[English](README.md)

Arduino-ohjelma ohjaa kuljettajan ja matkustajan istuinlämmittimiä CAN-väylän kautta. Kummallekin istuimelle voi valita matalan tai korkean lämmitystehon tai sammuttaa lämmityksen.

## Ominaisuudet

- Istuimia ohjataan toisistaan riippumatta. Jos samalle istuimelle pyydetään molempia tehoja, korkea teho saa etusijan.
- Relelähdöt ovat käynnistyksessä pois päältä. Ohjain sammuttaa lämmityksen molemmilta istuimilta, kun kelvollisesta ohjausviestistä on kulunut yksi sekunti.
- Ohjain lähettää relelähtöjen tilat 100 ms välein.

## Laitteisto ja käyttöönotto

Tarvitset Arduino-yhteensopivan kortin ja SPI-väylään kytketyn MCP2515-CAN-moduulin, jossa on 8 MHz:n kide. Väylänopeus on 83,3 kbit/s.

| Pinni | Käyttö |
| --- | --- |
| D6 | Kuljettajan matalan tehon releohjaus |
| D7 | Kuljettajan korkean tehon releohjaus |
| D8 | Matkustajan matalan tehon releohjaus |
| D9 | Matkustajan korkean tehon releohjaus |
| D10 | MCP2515:n SPI-piirivalinta (CS) |
| D11 | MCP2515:n SPI MOSI (SI) |
| D12 | MCP2515:n SPI MISO (SO) |
| D13 | MCP2515:n SPI-kello (SCK) |

Käytä klassisessa Arduino Nanossa 6-napaista liitintä pinneille D6–D11 ja 2-napaista liitintä vierekkäisille ICSP-pinneille 1 ja 3. Tunnista pinni 1 ennen liittimen asentamista. [Arduino Nanon pinnijärjestys](https://docs.arduino.cc/resources/pinouts/A000005-full-pinout.pdf)

- **Nanon 6-napainen liitin D6-päästä lukien.** D6 → IN1, D7 → IN2, D8 → IN3, D9 → IN4, D10 → MCP2515 CS, D11 → MCP2515 SI.
- **Nanon 2-napainen ICSP-liitin.** Pinni 1 (D12) → MCP2515 SO, pinni 3 (D13) → MCP2515 SCK.
- **Virransyöttö.** Jaa reguloitu 5 V ja yhteinen GND erikseen Nanolle sekä 5 V:n rele- ja CAN-korteille. Kytke Nanon syöttö sen 5V-pinniin.
- **CAN-moduuli.** Jätä INT vapaaksi. Kytke ruuviliittimen H-napa CAN_H:hon ja L-napa CAN_L:ään.

Releohjaukset ovat aktiivisia matalalla tasolla. Kun testaat johdotusta erillisellä testiohjelmalla, irrota lämmittimet ja niiden 12 V:n syöttö. Aktivoi D6–D9 yksi kerrallaan ja varmista, että IN1–IN4 reagoivat järjestyksessä.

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

Viestissä on yksi datatavu (DLC 1). Bitit 7–4 ovat samassa järjestyksessä kuin ohjausviestissä. Arvo 1 tarkoittaa aktiivista Arduino-lähtöä. Bitit 3–0 ovat nollia. Tilat luetaan Arduinon lähtöpinneistä.
