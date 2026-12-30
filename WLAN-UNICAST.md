# WLAN-Unicast für Ampeln und Displays

**Ab C-Host 0.2.188.** Für Geräte mit 0.2.187 gilt [WLAN-Startampel mit Bestätigung](WLAN-STARTAMPEL.md). Der dortige Farbtest und die Antworten auf Port 5017 bleiben getrennt.

## Empfänger einrichten

1. Bindet auf dem Empfänger einen UDP-Socket an den gewünschten Port, zum Beispiel `5017` für die Ampel oder `5018` für ein Display. Filtert nach der IP-Adresse des C-Hosts. Verwendet ein vertrauenswürdiges WLAN. Die Pakete sind unverschlüsselt, der Absender ist nicht authentifiziert.
2. Öffnet bei leerer Lobby am C-Host **Zeitnahme → WLAN-Unicast** oder `http://<C-Host-IP>/unicast`. Tragt die IPv4-Adresse des Empfängers im selben privaten Subnetz und dessen UDP-Port von 1 bis 65535 ein. Wählt das Profil und speichert. Löscht die IP-Adresse und speichert erneut, um die Zeile abzuschalten.
3. Der Host speichert bis zu vier Ziele. Als Ziel zählt eine Kombination aus IP und Port. Sie muss auch gegenüber der separaten WLAN-Startampel eindeutig sein. Ab Werk sind alle Ziele deaktiviert. Es gibt keinen Broadcast.
4. Zum Prüfen zeigt `GET /unicast?json=1` die gespeicherten `targets`, den Betriebszustand `online`, die an den Netzwerkstack übergebenen Pakete `sent` und die Sendefehler `errors`. Diese Zähler starten bei Änderung der Ziele und beim Neustart neu. Sie sagen nichts über die Zustellung aus. Nach einem Neustart können bereits Pakete gesendet werden, während das WLAN noch die Verbindung zum Empfänger aufbaut. Beobachtet, ob der Fehlerzähler weiter steigt.

## Datagramme zuordnen

Ein Datagramm enthält genau ein UTF-8-JSON-Objekt mit maximal 1200 Byte. Es gibt keine Antwortpflicht. Der C-Host wartet auf keinen Empfänger. Die Daten kommen auch ohne geöffnete Webseite. Beide Profile erhalten die Ampel. Nur das Display erhält die folgenden zwei weiteren Pakettypen mit Daten aus Race Monitor und Live Events.

Alle Typen verwenden `v: 1`. Prüft `type` und `v` und ignoriert unbekannte Felder. `boot` bezeichnet die Sendefolge. Nach ihrem Wechsel alte Zwischenstände verwerfen. `seq` ist die Nummer eines Zustands oder Ereignisses innerhalb der Folge. Nummern können Lücken haben. Vergleicht sie je Pakettyp. Ein neueres Live-Ereignis kann zwischen den Zeilen eines Monitorstands ankommen. Bei Empfangsausfall sollte die Anzeige nach einigen Sekunden als veraltet gekennzeichnet werden.

### Beide Profile · chost.light

```json
{"v":1,"boot":123,"seq":11,"type":"chost.light","time":1800000000,"color":"yellow","phase":3,"yellow":false,"running":true,"finished":false,"clockRunning":false}
```

Der Host sendet bei einem Wechsel und wiederholt den Zustand etwa einmal pro Sekunde mit derselben `seq`. `time` ist die Unixzeit in Sekunden beim Senden. Bei Wiederholungen nur die Empfangszeit aktualisieren. Verwendet `color` für die Ausgabe und startet keinen eigenen Countdown.

| Feld | Bedeutung |
|---|---|
| `color` | `prepare` für Bereitschaft, `red`, `yellow`, `green` oder `off` |
| `phase` | Live-Event `start-light`. 0 außerhalb der Startfolge, 1 und 2 Rot, 3 Gelb, 4 Grün |
| `yellow` | Gelbe Flagge. Im Beispiel ist die Ampel gelb und die Flagge inaktiv. |
| `running`, `finished`, `clockRunning` | Lauf aktiv, Lauf beendet, Rennuhr läuft. Der Lauf kann bereits vor der Freigabe aktiv sein. |

Das [ESP32-Empfangsbeispiel](ChostAmpel/ChostAmpel.ino) kann die Farbe auf Port 5017 ausgeben. Für eine Matrix wertet ihr zusätzlich `phase` und `yellow` aus. Eine gesendete Bestätigung wird bei diesem Profil ignoriert.

### Display · chost.monitor

```json
{"v":1,"boot":123,"seq":12,"type":"chost.monitor","index":0,"count":1,"sessionId":"a1-2","ready":true,"remote":false,"raceType":2,"lapCount":10,"durationSeconds":300,"running":true,"finished":false,"aborted":false,"yellow":false,"yellowRestarting":false,"elapsedMs":32520,"clockRunning":true,"individual":false,"lapLimitReached":false,"finishing":false,"driver":{"id":"27","name":"Alex","vehicleName":"GT","driverType":"human","connected":true,"laps":2,"currentLap":3,"livePosition":1,"lapState":"running","last":12.3,"best":12.1,"total":24.4}}
```

Der Host verwendet denselben Rennstand wie `/race-monitor/state`. Er sendet ihn ungefähr jede Sekunde sowie nach Licht- und Ereignisänderungen beim nächsten verfügbaren Monitorzyklus. Pro Fahrer kommt ein Paket mit demselben Rennstand und jeweils einem `driver`. Sammelt die Zeilen je `boot` und `seq` anhand von `index` von 0 bis `count - 1`. Doppelte Zeilen ersetzen. Zeigt die vollständige Tabelle, sobald alle Zeilen vorliegen. Bei einer Lücke auf die nächste vollständige Tabelle warten. `count: 0` kommt als einzelnes Paket mit `index: 0` ohne `driver` und leert die Anzeige.

| Felder | Bedeutung |
|---|---|
| `sessionId`, `ready`, `remote` | Laufkennung, Stand verfügbar, Anzeige eines anderen Hosts im Verbund |
| `raceType`, `lapCount`, `durationSeconds` | Format und Vorgaben. 0 Training, 2 Rundenrennen, 3 Zeitrennen |
| `running`, `finished`, `aborted`, `automaticStart`, `individual` | Laufstatus und Startmodus |
| `lapLimitReached`, `finishing`, `yellow`, `yellowRestarting`, `clockRunning`, `elapsedMs` | Rundenziel, Auslauf, gelbe Flagge, Wiederfreigabe, Uhr und verstrichene Millisekunden |
| `driver.id`, `name`, `driverType`, `vehicleName`, `connected` | Die ID ist eine Dezimalzeichenfolge, damit große Kennungen in JavaScript erhalten bleiben. Fahrertyp `human` oder `npc` |
| `laps`, `currentLap`, `lapState`, `provisionalLaps` | Gewertete Runden, aktuelle Runde, Status und vorläufige Runden |
| `last`, `best`, `total` | Letzte, beste und gesamte gewertete Zeit in Sekunden einschließlich Strafzeit |
| `livePosition`, `resultPosition`, `finishOrder`, `part`, `positionLap` | Laufende Platzierung, Ergebnis, Zieleinlauf, aktuelles Streckenteil und zugehörige Runde |

Einige Felder sind nur bei gültigem Messwert oder passendem Modus vorhanden. Verwendet `driver.id` zur Zuordnung. Der Zeilenindex ist keine Platzierung.

### Display · chost.event

```json
{"v":1,"boot":123,"seq":13,"type":"chost.event","event":"race-update","data":{"type":"lap","id":9,"sessionId":"a1-2","receivedUptimeMs":72310,"driver":{"id":"27","name":"Alex","vehicleName":"GT","driverType":"human"},"lap":{"number":3,"seconds":12.4,"penaltySeconds":0}}}
```

Der Host sendet diese Ereignisse einzeln bei ihrem Auftreten. Je nach Ereignis enthält `data` die ursprüngliche Ereignisnummer `id`, `sessionId`, die Zeit seit Hoststart in Millisekunden `receivedUptimeMs` und den Fahrer mit denselben Stammdaten wie im Monitor. Die UDP-Ausgabe enthält eine Auswahl der Webdaten. Transponderkennungen und interne Kennungen für die Startaufstellung bleiben außen vor.

| `event` | Inhalt von `data` |
|---|---|
| `race-update` | `type` ist `start`, `lap` oder `finish`. Eine Runde enthält `lap.number`, `lap.seconds` und die separat ausgewiesene `lap.penaltySeconds`. |
| `race-penalty` | `lapNumber`, `penaltySeconds` und `totalPenaltySeconds` |
| `track-gap` | `lap` als Rundennummer, `resolved` und `parts` mit bis zu 64 Streckenteilen. Bei längeren Listen kommt `truncated: true` hinzu. |
| `race-halfway` | Die Rennmitte ist erreicht. `data` ist leer. |

UDP kann Pakete verlieren, verdoppeln oder umsortieren. Live-Ereignisse werden nicht nachgeliefert. Für die laufende Tabelle und die Zielplatzierung gelten die Monitorstände. Tests aus der Weboberfläche können ebenfalls Ereignisse auslösen. Sie sind an der Testkennung in `sessionId` zu erkennen.
