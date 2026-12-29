# Eigene WLAN-Startampel am C-Host

**C-Host 0.2.187 · UDP-Unicast · Port 5017 · JSON-Protokoll Version 1**

Der C-Host sendet bei einem Wechsel der Startampel oder der gelben Flagge ein JSON-Objekt an **eine gespeicherte IPv4-Adresse**. Ein ESP32, eine Matrix oder ein Display kann die Befehle direkt verarbeiten. Für den Empfang braucht ihr weder Bluetooth noch eine offene Webseite, ein Betreiberzertifikat oder eine Cloud-Verbindung.

[ESP32-Beispiel öffnen](ChostAmpel/ChostAmpel.ino) · [Einrichtung am C-Host](https://github.com/DasSam441/C-Host-Handbuch#wlan-startampel) · [Fehlersuche](#fehlersuche)

## In fünf Schritten zum ersten Signal

1. Verbindet C-Host und Empfänger mit demselben vertrauenswürdigen privaten IPv4-Subnetz. Öffnet am C-Host **Zeitnahme → WLAN-Startampel** oder `http://<C-Host-IP>/track-light`. Oben steht die Adresse des C-Hosts.
2. Für den eigenen ESP32 speichert ihr [ChostAmpel.ino](ChostAmpel/ChostAmpel.ino) im Ordner `ChostAmpel`. Tragt in einer privaten Kopie `WIFI_NAME`, `WIFI_PASSWORD` und die angezeigte C-Host-Adresse als `CHOST_IPV4` ein. Teilt diese Kopie nicht. Verwendet Arduino-ESP32 3.3.12 und ArduinoJson 7.4.3. Wählt das Board des **Empfängers** und ladet den Sketch dort hoch. Der serielle Monitor zeigt bei 115200 Baud dessen IPv4-Adresse. Bei einer fertigen C5 Ampel genügt stattdessen der Eintrag der C-Host-IP unter **WLAN → C-Host · Startampel**.
3. Tragt die **IPv4-Adresse des Empfängers** am C-Host ein und wählt **Speichern**. Nur die reine Adresse eingeben, ohne `http://`, Port oder Pfad. Ein leeres Feld und **Speichern** schalten den Versand ab. Bei einer Adressänderung die Zuordnung aktualisieren.
4. Wählt bei leerer Lobby zuerst **Verbinden**, danach **Rot → Gelb → Grün testen**. Der Test sendet `prepare` und wartet auf dessen erfolgreiche Bestätigung. Anschließend kommen `red`, `yellow` und `green` im Abstand von einer Sekunde. **Schnelltest · 100 ms** verwendet 100 ms. Beide Tests enden mit Grün. Mit **Aus** sendet ihr `off`.
5. Der Beispielsketch schreibt die Befehle in den seriellen Monitor und schaltet auf Boards mit `RGB_BUILTIN` die eingebaute adressierbare LED. Für eine 8×8-Matrix ersetzt ihr die Ausgabe in `showLight()`. Bestätigt die Übernahme erst, wenn die Ausgabe den Befehl angenommen hat. Bei einem Fehler liefert die Funktion `false`.

## Was über das WLAN geht

Jedes UDP-Datagramm enthält genau ein JSON-Objekt in UTF-8 ohne angehängtes Nullbyte. Nutzt die vom Socket gelieferte Paketlänge. Die folgenden Adressen, Ports und Kennungen sind Beispiele.

| Richtung | Absender | Ziel |
|---|---|---|
| Befehl | C-Host `192.168.1.20:49172` | Ampel `192.168.1.40:5017` |
| Antwort | Ampel `192.168.1.40:5017` | C-Host `192.168.1.20:49172` |

**Der Rückweg ist wichtig.** Bindet den Empfänger an UDP-Port `5017`. Sendet die Antwort über denselben Socket an die IP-Adresse und den Quellport des gerade empfangenen Pakets. Der C-Host wählt seinen Quellport selbst. Er akzeptiert nur Antworten von der gespeicherten Empfängeradresse und von Port `5017`.

### 1. Verbindung vorbereiten

Der C-Host sendet beispielsweise

```json
{"type":"chost.light","v":1,"boot":123,"seq":1,"color":"prepare","time":1800000000}
```

Sobald eure Ausgabe bereit ist, genügt diese Antwort

```json
{"type":"chost.ack","v":1,"boot":123,"seq":1,"stage":3}
```

Ein Empfänger mit direkt angeschlossener LED kann sofort Stufe 3 senden. **Nur Stufe 1 oder 2 reicht für den Farbtest nicht aus.** Kommt innerhalb von etwa fünf Sekunden keine erfolgreiche Vorbereitung, beginnt die Testfolge nicht.

### 2. Farbwechsel empfangen

```json
{"type":"chost.light","v":1,"boot":123,"seq":2,"color":"red","time":1800000001}
```

Antwort nach der Übernahme von Rot, hier mit optionalen Messwerten

```json
{"type":"chost.ack","v":1,"boot":123,"seq":2,"stage":3,"forwardUs":340,"ackMs":12,"confirmedMs":-1}
```

| Feld im Befehl | Typ und Bedeutung |
|---|---|
| `type` | Zeichenkette, genau `chost.light` |
| `v` | Ganze Zahl, derzeit `1` |
| `boot` | Zufällige Kennung der Sendefolge von 1 bis 1.073.741.823. Bei einem Neustart oder nach Ausschöpfen des Zählers beginnt eine neue Folge. |
| `seq` | Laufende Befehlsnummer von 1 bis 1.073.741.823 innerhalb einer Folge. Bei Wiederholungen bleibt sie gleich. |
| `color` | Einer der fünf Werte aus der folgenden Tabelle, jeweils kleingeschrieben |
| `time` | Unixzeit des C-Hosts in Sekunden beim Senden. Bei noch nicht synchronisierter Uhr kann die Zeit ungültig sein. Für Reihenfolge und Bestätigung verwendet ihr `boot` und `seq`. |

| `color` | Verhalten des Empfängers |
|---|---|
| `prepare` | Ausgabe vorbereiten und Bereitschaft bestätigen. Kein Farbwechsel erforderlich. |
| `red` | Rot anzeigen. Beide roten Startphasen ergeben zusammen einen Rotbefehl. |
| `yellow` | Gelb anzeigen. Das kann die gelbe Startphase oder eine gelbe Flagge sein. Die Ursache ist im Paket nicht enthalten. |
| `green` | Grün anzeigen. Die Rennfreigabe kommt vom Host. Grün nie selbst aus einem Countdown ableiten. |
| `off` | Leuchten ausschalten und eine eventuell laufende lokale Folge beenden. |

`idle` ist ein lokaler Anzeigestatus des Hosts. Auf dem Draht sendet der C-Host in 0.2.187 ausschließlich die sechs genannten Felder. Angaben wie `sector`, Helligkeit, Rundenzeiten und Fahrerdaten fehlen. Diese Schnittstelle sendet kein regelmäßiges vollständiges Statusbild. Ein später eingeschalteter Empfänger erfährt den nächsten Wechsel. Für ein Display mit Renn- und Fahrerdaten könnt ihr in 0.2.187 über HTTP `GET /race-monitor/state` sowie den Ereignisstrom `GET /live-events?monitor=1` am C-Host nutzen. Dafür gelten die Zugriffsregeln der Weboberfläche.

## Bestätigungen und Wiederholungen

Die Antwort enthält `type: "chost.ack"`, `v: 1`, die **unveränderten Zahlen** `boot` und `seq` des empfangenen Pakets sowie die ganze Zahl `stage`. Sendet nur Stufen, die eure Hardware tatsächlich erreicht hat.

| `stage` | Bedeutung |
|---|---|
| 1 | Paket empfangen. Der Host beendet seine Wiederholungen. |
| 2 | Befehl an den Ausgabetreiber weitergegeben. |
| 3 | Vorbereitung erfolgreich oder gewünschter Zustand übernommen. Damit ist der Befehl abgeschlossen. |
| 4 | Befehl fehlgeschlagen. Beispiel bei nicht verfügbarer Ausgabe siehe unten. |

```json
{"type":"chost.ack","v":1,"boot":123,"seq":2,"stage":4}
```

- Ohne erste gültige Antwort wiederholt der Host den aktuell offenen Befehl nach etwa 100 und 200 ms. Beim Schnelltest sendet er jede der drei Farben nur einmal. Die Vorbereitung darf er wiederholen.
- Gleiche Kombination aus `boot` und `seq` vom selben Absender bedeutet Wiederholung. Gebt die letzte Bestätigung erneut zurück, ohne den Befehl ein zweites Mal auszuführen. Verwerft kleinere Nummern innerhalb derselben Folge sowie verspätete Pakete der unmittelbar vorherigen Folge. Eine neue `boot`-Kennung kann wieder bei `seq: 1` beginnen.
- Der nächste Befehl ersetzt den offenen. Der Host wertet nur Antworten zur aktuellen Kombination aus. Ohne Abschluss meldet er nach rund 8,5 Sekunden einen Fehler, falls der Befehl noch aktuell ist. Weder der Lauf noch die nächsten Testfarben warten darauf.
- Die Antwort muss kürzer als 224 Byte sein. Die C5-Referenzampel nimmt Befehle unter 192 Byte an. Der Host verschickt in 0.2.187 höchstens 159 Byte pro Befehl.

### Messwerte

Der Empfänger kann `forwardUs` (Bearbeitungszeit bis zur Übergabe in Mikrosekunden), `ackMs` (Zeit bis zur Treiberquittung in Millisekunden) und `confirmedMs` (Zeit bis zur Zustandsbestätigung in Millisekunden) als ganze Zahlen ergänzen. Unbekannte Werte weglassen oder `-1` senden. Bei der C5-Referenzampel kann `confirmedMs` auch bei erfolgreicher Quittung `-1` bleiben.

Unter `GET /track-light?json=1` zeigt der Host zusätzlich `receivedUs` bis zur ersten gültigen Antwort, `roundTripUs` bis Stufe 3, `attempts` für die Sendeversuche und `failed` für Fehler. Bei der Testfolge enthält `samples[].at` die Sendezeit der jeweiligen Farbe in Millisekunden ab Rot. Diese Werte messen keine optische Schaltzeit.

## Fehlersuche

| Beobachtung | Prüfen |
|---|---|
| Kein Paket am Empfänger | Stimmt die gespeicherte Ziel-IP? Ist das Gerät im selben privaten Subnetz und lauscht es auf UDP 5017? Erlaubt das WLAN Verkehr zwischen den Geräten? |
| Nur `prepare` kommt an | Mit `stage: 3` vom Port 5017 an den empfangenen Quellport antworten. `boot` und `seq` als Zahlen übernehmen. |
| Farbe erscheint mehrfach | Doppelte Befehle nur erneut bestätigen. Die Ausgabe für dieselbe Nummer nicht neu starten. |
| Eine Bestätigung fehlt beim Schnelltest | Die nächste Farbe kann schon fällig sein. Für Einzelmessungen **Rot**, **Gelb**, **Grün** und **Aus** getrennt auslösen. |
| Das Display braucht die Ursache von Gelb | `color` allein enthält sie nicht. Über `/race-monitor/state` lässt sich `yellow` abfragen. |

Verwendet das Protokoll nur in einem vertrauenswürdigen lokalen Netz. Filtert am Empfänger die konfigurierte C-Host-IP. Die UDP-Pakete sind unverschlüsselt und die IP-Prüfung authentifiziert den Absender nicht kryptografisch. Bei Paketverlust oder Verbindungsabbruch kann der letzte angezeigte Zustand stehen bleiben. Maßgeblich für den Rennstart bleibt der C-Host.
