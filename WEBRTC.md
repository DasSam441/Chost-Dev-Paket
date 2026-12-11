# Externe Zeitnahme über WebRTC

Erprobt am 11. Dezember 2026 mit NanoTimer auf dem iPad und einem realen ESP32-C5 mit PSRAM. Der geprüfte lokale Firmwarebuild basiert auf 0.2.167. Die veröffentlichte 0.2.167 enthält diesen WebRTC-Transport noch nicht. [Prüfstand](PRUEFSTAND.md#nanotimer-auf-dem-ipad-über-webrtc)

## Verbindung aufbauen

Der C-Host läuft im Modus **Externe Zeitnahme** und ist bereits im SilentServer-Portal gebunden. Browser und C-Host brauchen einen direkten IPv4-Weg im selben WLAN oder lokalen Netz. Die Anwendung verwendet die vorhandenen Timing-v2-Betreiberfreigaben und Rechte.

1. Der Browser öffnet eine `RTCPeerConnection({iceServers: []})` und einen zuverlässigen, geordneten DataChannel namens `chost-timing-v2`. Er sendet sein vollständiges SDP-Offer nach Abschluss der ICE-Sammlung über das angemeldete Backend der Zeitnahme.
2. SilentServer stellt das Offer dem gebundenen C-Host zu und gibt dessen vollständiges Answer an das Backend zurück. Das Backend nutzt den bestehenden mTLS-Betreiberzugang unter `https://silentserver.eu:47890/chost/api/v1/webrtc/client` mit verifiziertem Kontonachweis. Die Browser-App nutzt den eigenen, authentifizierten Backend-Endpunkt. Rundenzeiten, Live-Stream und Steuerung laufen direkt über den Kanal im WLAN.
3. Sobald der DataChannel offen ist, quittiert der C-Host die Origin. Anschließend verwendet der Browser die vorhandenen Timing-v2-Anfragen. `ChostClient` unterstützt dafür eine eigene `fetch`-Implementierung.
4. Beim Trennen zuerst den DataChannel schließen. Nach dessen `close`-Ereignis oder einer kurzen Frist den Peer schließen. Ein neuer Versuch braucht einen neuen Signalisierungsaustausch. Der Testbuild begrenzt die blockierende DTLS-Schleife auf acht Sekunden, damit der C-Host den Peer freigeben und weitere Angebote abfragen kann.

## Binärnachrichten

`channel.binaryType = 'arraybuffer'` setzt den Empfangstyp. Zum Senden `Uint8Array` oder `ArrayBuffer` verwenden. Typ, ID und Route sind jeweils ein Byte. IDs sind 1–255 und bleiben bis zum Ende oder Abbruch der jeweiligen Anfrage reserviert. Der C-Host unterstützt zwei parallele Anfragen pro Kanal, etwa Live-Stream und RPC.

| Richtung | Hex-Präfix | Inhalt |
| --- | --- | --- |
| Browser → C-Host | `06` | UTF-8 der exakten `location.origin` |
| C-Host → Browser | `07` | Origin quittiert, genau ein Byte |
| Browser → C-Host | `01 <ID> <Route>` | Bei POST der bestehende UTF-8-Body bis 16 KB |
| Browser → C-Host | `02 <ID>` | Laufende Anfrage abbrechen |
| C-Host → Browser | `03 <ID>` | Bis zu 1.000 rohe HTTP-Antwortbytes |
| C-Host → Browser | `04 <ID>` | Antwort beendet |
| C-Host → Browser | `05 <ID>` | Transportfehler |

Erst nach `07` die erste Anfrage senden. Für `GET /timing/v2/info` mit ID 1 sind das exakt `01 01 01`. Die Frame-Payload beginnt bei `03 01` mit der HTTP-Statuszeile. Frames anhand ihrer ID zuordnen und Status, Header bis `CRLF CRLF` und Body über beliebige Framegrenzen lesen. Bei `02 <ID>` wird der Slot am C-Host sofort freigegeben. Ein eigener Abschlussframe entfällt. Der Browser verwirft eventuell noch eintreffende Antwortteile der abgebrochenen ID.

| Route | Timing-v2-Anfrage | Body |
| --- | --- | --- |
| `01` | `GET /info` | leer |
| `02` | `GET /challenge` | leer |
| `03` | `POST /connect` | JSON mit `grant` und `proof` |
| `04` | `POST /rpc` | bestehender verschlüsselter Frame (`application/jose`) |
| `05` | `POST /stream` | JSON mit `subscription` und `proof` |
| `06` | `POST /archive` | JSON mit `subscription` und `proof` |
| `07` | `GET /challenge?purpose=archive` | leer |

Die Pfade beginnen mit `/timing/v2`. Der C-Host ergänzt die internen HTTP-Header. Der fachliche Status eines erfolgreichen RPC-Transports steht in der entschlüsselten Antwort. Heartbeats gehören zum offenen Stream nach `subscribe`. Dessen `application/x-chost-stream`-Antwort endet mit `Connection: close` und verwendet kein HTTP-Chunked-Transfer.
