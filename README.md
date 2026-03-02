# Nano Walkie Talkie nRF24L01 + OLED

## Release
**Versione:** v1.0.3  
**Data:** 2026-03-02

Dettagli versione: vedi `RELEASE_NOTES.md`.

## Descrizione
Progetto walkie-talkie digitale su Arduino Nano (ATmega328P) con modulo **nRF24L01** e libreria **RF24Audio** per streaming audio realtime.

Include interfaccia utente su display **OLED SSD1306 128x64 (I2C)** con:
- canale radio selezionato
- stato radio **RX/TX** con icona
- intensità segnale ricevuto (stima basata su `testRPD`)
- indicazione pulsanti `UP`/`DOWN`
- freccia grafica temporanea su cambio canale

## Caratteristiche principali
- Trasmissione/ricezione audio realtime con RF24Audio
- Pulsante PTT con gestione robusta (ISR leggera + debounce software)
- Doppio pulsante canale RF `UP`/`DOWN` (1..125, con wrap)
- Feedback grafico canale con freccia `UP`/`DOWN` su OLED (500 ms)
- Supporto `INPUT_PULLUP` configurabile
- UI OLED aggiornata periodicamente
- Licenza MIT inclusa nel progetto

## Istruzioni d'uso
- Accensione: il nodo parte in ascolto (RX).
- PTT (D3): tieni premuto per trasmettere (TX), rilascia per tornare in ricezione (RX).
- Canale `UP` (D4): incrementa il canale RF.
- Canale `DOWN` (D5): decrementa il canale RF.
- Range canali: da 1 a 125 con ritorno automatico (wrap).

## Display OLED (SSD1306)
- `CH`: canale RF attivo.
- Freccia grafica vicino a `CH`: direzione ultima variazione canale (`UP`/`DOWN`).
- `SIG`: livello segnale ricevuto in 4 barre (stima qualitativa, non RSSI assoluto).
- `RX`/`TX`: stato radio corrente con icona dedicata.
- Indicatori in basso `UP` e `DOWN`: mostrano lo stato dei pulsanti canale.

## Hardware previsto
- Arduino Nano ATmega328P (new bootloader)
- nRF24L01+
- OLED SSD1306 I2C 128x64
- Pulsante PTT
- Pulsante canale UP
- Pulsante canale DOWN

## Pin utilizzati
- nRF24L01 CE: D7
- nRF24L01 CSN: D8
- PTT: D3
- Canale UP: D4
- Canale DOWN: D5
- OLED I2C: SDA/SCL hardware della board

## Dipendenze PlatformIO
Configurate in `platformio.ini`:
- `nrf24/RF24 @ ^1.5.0`
- `https://github.com/TMRh20/RF24Audio.git`
- `olikraus/U8g2 @ ^2.36.8`

## Build e upload
```bash
pio run
pio run -t upload
pio device monitor -b 115200
```

## Configurazione rapida
- Logica pulsanti: `USE_INPUT_PULLUP = true` nel sorgente principale.
- Se usi resistenze pull-down esterne, imposta `USE_INPUT_PULLUP = false`.

## Note operative
- La misura di “intensità segnale” non è un RSSI assoluto: è una stima qualitativa.
- Assicurarsi di alimentare correttamente il modulo nRF24L01 (consigliato filtro/condensatore vicino al modulo).

## Licenza
Distribuito sotto licenza MIT. Vedi file `LICENSE`.
