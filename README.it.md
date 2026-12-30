# SmartCube Tab5 - il cubo di Rubik Bluetooth sul M5Stack Tab5

![SmartCube Tab5](docs/cover.png)

🇬🇧 [Read in English](README.md)

**SmartCube Tab5** collega uno smart cube Bluetooth al **Tab5** di M5Stack e segue ogni mossa: scramble
guidato, tempo automatico, lezioni passo per passo e allenamento su OLL e PLL. Senza telefono e senza PC.

di **IU1OLR** - YouTube [@iu1olr](https://youtube.com/@iu1olr)

> ### ⚠️ BETA - cerco chi lo provi
> Il collegamento Bluetooth funziona con un vero **GAN 356 i Carry**. **Rubik's Connected / GoCube e gli altri
> GAN sono ancora da provare.** Manda le tue prove (riuscite o no!) a **iu1oscarlimaradio@gmail.com** o apri una
> [segnalazione](https://github.com/PaoloIU1OLR/Smart-Cube-Tab5/issues), con il modello del cubo e una foto dello schermo.

![Menu](docs/home.png)

*Le schermate vengono dal simulatore. L'app è in italiano e in inglese.*

## Cubi

| Cubo | Stato |
|---|---|
| GAN 356 i Carry | **provato, funziona** |
| Rubik's Connected, GoCube | previsto, da provare |
| Altri GAN "Gen2": i Carry S, 356 i3, 12 ui, Mini ui, Monster Go 3Ai | previsto, da provare |
| GAN Gen3 / Gen4: i Carry 2, 12 ui Maglev, 14 ui | non ancora |
| Nessuno smart cube | scramble, tempo a mano e lezioni su un cubo disegnato |

## Cosa fa

- **Collegamento guidato** per ogni tipo di cubo, con passaggi a schermo e suggerimenti se non viene trovato
- **Scramble seguito mossa per mossa**: stato casuale, partendo dal cubo com'è; se sbagli ti dice come tornare indietro
- **Cronometro automatico**: ispezione di 15 secondi, parte alla prima mossa, si ferma a cubo risolto
- **Tempi**: migliore, media di 5 e di 12, mosse al secondo, tempi di croce / F2L / OLL / PLL; elenco completo in `/smartcube_tempi.csv` sulla SD
- **Lezioni sul tuo cubo**: lettere delle mosse, metodo a strati (croce e angoli con il bianco in alto, poi si capovolge), CFOP. L'app legge il cubo e ti dà il passo dopo. Roux: spiega le tappe e segna quelle fatte
- **Allenamento** su tutti i 57 OLL e i 21 PLL, con tempo di riconoscimento e di esecuzione
- Cubo 3D in stile fumetto, con una freccia bianca che mostra il verso della mossa (due punte: mezzo giro), orizzontale e verticale con rotazione automatica, italiano / inglese
- Tab5 Keyboard facoltativa
- Funziona da sola o come app della **OLR OS**: la casetta in alto a sinistra ti riporta alla OLR OS

| | |
|---|---|
| ![Scelta del cubo](docs/connect_choose.png) | ![Controllo del cubo](docs/connect_check.png) |
| ![Scramble](docs/timer_scramble.png) | ![Fine risoluzione](docs/timer_done.png) |
| ![Lezioni](docs/lessons.png) | ![Metodo a strati](docs/layers.png) |
| ![Capovolgi il cubo](docs/flip.png) | ![Ultimi angoli](docs/last_corners.png) |
| ![CFOP](docs/cfop_oll.png) | ![Casi](docs/cases.png) |
| ![I miei tempi](docs/stats.png) | <img src="docs/portrait.png" width="260" alt="Verticale"> |

## Installazione

Il modo più semplice: il [web flasher IU1OLR](https://paoloiu1olr.github.io/iu1olr-firmware/).

| File in [`bin/`](bin) | Uso |
|---|---|
| `SmartCubeTab5_v0.5.bin` | solo app - da installare con **M5Launcher** dalla SD |
| `SmartCubeTab5_v0.5_merged.bin` | immagine completa - da scrivere all'indirizzo **0x0** (web flasher / esptool / M5Burner) |

## Primo avvio

1. Chiudi l'app del cubo sul telefono, o spegni il Bluetooth del telefono: il cubo parla con uno solo alla volta.
2. Scegli il tuo cubo e sveglialo girando una faccia.
3. Tienilo con il **bianco sopra e il verde davanti** e controlla che il disegno sia uguale. Se è diverso, risolvi il cubo una volta e tocca **Azzera**.

**"Il Bluetooth non risponde"?** Non dipende dal cubo: la radio del Tab5 è un chip a parte (ESP32-C6) con un firmware
suo, e alcune versioni non vanno d'accordo con questa app. La schermata mostra i numeri di versione: mandami una foto.
L'app non aggiorna né modifica mai il C6.

## Tastiera

Frecce e INVIO: pulsanti. ESC: menu. SPAZIO: tempo, o mossa successiva sul cubo disegnato.
Senza cubo collegato, `u r f d l b` girano le facce, maiuscole in senso antiorario.

## Versioni

- **v0.5** - cubo ridisegnato nello stile dell'immagine d'avvio, con i bordi morbidi; freccia bianca che si muove con la faccia da girare.
- **v0.4.1** - metodo a strati: bianco in alto per croce e angoli bianchi, poi bianco sotto, e di nuovo bianco in alto per girare gli
  ultimi quattro angoli, con l'avviso "capovolgi il cubo". Casetta della OLR OS in tutte le schermate. Lettura della SD più affidabile.
- **v0.2** - funziona come app della OLR OS
- **v0.1** - prima versione

## Compilazione

Sorgenti in [`src/SmartCubeTab5`](src/SmartCubeTab5). Arduino IDE, scheda **M5Tab5** (core M5Stack 3.3.x), PSRAM
**Enabled**, partizione **Huge APP (3MB No OTA/1MB SPIFFS)**, USB Mode **Hardware CDC and JTAG**.
Librerie: M5Unified, M5GFX e, per la tastiera, M5Unit-KEYBOARD.

## Crediti e note

- Protocollo GAN da [gan-web-bluetooth](https://github.com/afedotov/gan-web-bluetooth) di Andy Fedotov; protocollo GoCube da
  [gocube-protocol](https://github.com/oddpetersson/gocube-protocol) di oddpetersson. Dettagli in [THIRD_PARTY.md](THIRD_PARTY.md).
- Progetto non ufficiale, non collegato a Rubik's, GoCube, GAN o M5Stack.

## Licenza

Solo uso non commerciale: [PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/)
con condizioni aggiuntive - vedi [LICENSE](LICENSE).

Se il progetto ti piace, una donazione è benvenuta: [paypal.me/PaoloRendano](https://paypal.me/PaoloRendano)

73 de IU1OLR
