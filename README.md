# C-Host – externe Zeitnahme und Rennleitung

**Deutsch** · [English](README.en.md) · [Español](README.es.md) · [Italiano](README.it.md)

## IPv6 nach einer WLAN-Wiederverbindung in 0.2.191 (Folge 393)

Der C-Host fordert zuvor aktiviertes IPv6 nach dem Neuaufbau der WLAN-Schnittstelle erneut an. IPv4 kann schon erreichbar sein, während der Host noch auf eine globale IPv6-Adresse wartet. Rufe bei einem Adresswechsel die Hostliste erneut ab und verwende die aktuelle `timingUrl`. Die Schnittstelle bleibt unverändert. [Prüfstand](PRUEFSTAND.md)

## Audio und Fahrer-Cockpit in 0.2.190

Die neuen Audioeinstellungen und das aufklappbare Cockpit verwenden bestehende Renndaten im Browser. An der Schnittstelle für externe Zeitnahmen ändert sich nichts. [Prüfstand](PRUEFSTAND.md)

## WLAN-Wiederverbindung in 0.2.189

Bleibt der Host im WLAN angemeldet und verliert seine IPv4-Adresse, fordert er nach acht Sekunden erneut eine Adresse an. Nach insgesamt 20 Sekunden ohne Adresse versucht er eine neue WLAN-Anmeldung. Die Schnittstelle für die Zeitnahme bleibt unverändert. [Prüfstand](PRUEFSTAND.md)

## HTTPS-Adresse über Discord oder ein anderes SilentServer-Konto

[Vom Portal-Login zur HTTPS-Adresse](HOST-VERKNUEPFUNG.md) · [Geräteauswahl im Browser](timing-address.mjs) · [Verbindung testen](#schnelltest-über-ipv6-und-https)

Das Betreiberzertifikat (`.p12`) weist euer Backend aus. Der Nutzer meldet
sich bei SilentServer etwa über Discord oder Google mit dem Konto an, dem
der C-Host unter **Meine Hosts** zugeordnet ist. Ein Discord-Login auf eurer
Seite allein reicht dafür nicht. Eine Suche nach fremden Discord-IDs ist
über diese Schnittstelle nicht vorgesehen.

Euer Backend sendet `start`, `exchange` und `list` über mTLS an
`POST https://silentserver.eu:47890/chost/api/v1/operators/timing-host`.
Der Nutzer wählt eine `hostId`. Der Browser verwendet die aktuelle `timingUrl`
einschließlich Port `8443` für die Live-Zeitnahme. Fehlt der Link noch,
[ruft das Beispiel die Liste mit Abstand erneut ab](HOST-VERKNUEPFUNG.md#wenn-die-adresse-fehlt-oder-die-verbindung-abbricht).
Die Freigabe für Messdaten und Rennleitung folgt beim Verbindungsaufbau.

## Fahrhilfen für Challenges ab 0.2.188

**Einheitliche Vorgaben für alle menschlichen Fahrer** gelten mit `driving.allowOwnDrivingSettings: false`. Die Einstellung ist ab Werk aus. Für eine Challenge **ohne Lenk- und Bremsassistent** setzt zusätzlich `steeringAssist` und `brakeAssist` auf `0`. Mit dem Schalter allein gelten die am Host eingestellten Werte, die auch Hilfen enthalten können.

Verbindet das [Browsermodul](chost-client.mjs) mit `timing.read` und `race.control` am eröffnenden Host im Modus **Externe Zeitnahme**. Konfiguriert die Challenge, bevor Fahrer beitreten. Das Beispiel prüft die Antwort und gibt keinen Start frei.

```js
if (!host.info.features?.includes('own-driving-settings-control-v1')) {
  throw Error('C-Host 0.2.188 oder neuer erforderlich');
}
const before = await host.acquire();
if (!before.canConfigure) throw Error('Auf eine leere Lobby warten');
const state = await host.configure({
  driving: {allowOwnDrivingSettings: false, steeringAssist: 0, brakeAssist: 0}
}, before.revision);
const driving = state.configuration.driving;
if (driving.allowOwnDrivingSettings !== false ||
    driving.steeringAssist !== 0 || driving.brakeAssist !== 0) {
  throw Error('Fahrhilfen prüfen, keine Startfreigabe');
}
```

Der vollständige Pfad in `await host.state()` (Operation `director`) und in der Antwort von `configure` lautet `configuration.driving.allowOwnDrivingSettings`. Das Browsermodul setzt die Hülle `configuration` selbst. Zum Freigeben individueller Setups genügt `await host.configure({driving: {allowOwnDrivingSettings: true}}, state.revision)`. Ein ausgelassenes Feld lässt die bisherige Einstellung bestehen. Der C-Host akzeptiert nur die JSON-Werte `true` und `false`. Ein falscher Typ ergibt `400 invalid_driving`.

- Die Einstellung bleibt über Neustarts und das Freigeben der Rennleitung hinaus gespeichert. Der Besitzer kann sie unter **Fahreinstellungen → Eigene Fahreinstellungen erlauben** ändern.
- Bei belegter Lobby kommt `409 configuration_requires_idle`. Mit `{defer: true}` als drittem Argument lässt sich die Änderung vormerken. Bei `pending.state === 'queued'` gelten noch die bisherigen Werte. Wartet auf die Übernahme und lest den Zustand erneut.
- Prüft vor der Startfreigabe die aktuellen Vorgaben und die `revision` erneut. Bei `409 configuration_changed` oder einem Konflikt die Freigabe zurückhalten. Bei automatischem Start und Einzelstart müssen die Vorgaben vor dem Beitritt feststehen.

### Ältere Hosts erkennen

| Firmware | Lesen und Ändern |
| --- | --- |
| Vor 0.2.169 | Die Option gibt es noch nicht. Lasst das Feld beim Schreiben weg. |
| 0.2.169 bis 0.2.187 | `true` bedeutet aktiv, bei deaktivierter Option fehlt das Feld in `driving`. Nur der Besitzer kann es am Host umschalten und speichern. Die externe Rennleitung darf den unveränderten Wert zurückgeben. Eine Änderung scheitert mit `403 own_driving_settings_read_only`, auch beim Vormerken. |
| Ab 0.2.188 | `GET /timing/v2/info` meldet `own-driving-settings-control-v1` in `features`. Der Host liefert den Schalter ausdrücklich als Boolean. Die berechtigte Rennleitung kann ihn ändern. |

### Welche Werte gelten pro Fahrer?

Über `clients` mit `section: "profile"` liefert der Host den [aktuellen Stand](#empfangene-clientdaten). `profile.reportedSettings` enthält die ursprüngliche App-Meldung oder `null`. Für die Wertung sind `profile.settingsAuthority` und `profile.effectiveSettings` maßgeblich.

- `"host"` gilt bei ausgeschaltetem Schalter sowie ohne gültiges individuelles Setup. Computergegner verwenden ihr eigenes vom Host erzeugtes Profil.
- `"driver"` gilt, wenn der Schalter aktiv ist und der Host ein gültiges Setup eines menschlichen Fahrers übernommen hat. Das umfasst Fahrmodus, Verbrauchsmodus, Lenkmodus, Lenk- und Bremsassistent, Reifen- und Kraftstoffmultiplikator sowie Wandkontakt. Seit 0.2.182 wird der alte Bremswert `1` im wirksamen Setup zu `2`. Zeitstrafe, Gelbfreigabe und Boost bleiben gemeinsame Regeln.

Die **lokale Laufdatei** enthält bei aktiver Option `settings.allowOwnDrivingSettings: true`. Bei einem übernommenen individuellen Setup stehen je Fahrer unter `effectiveDrivingAssists` die beiden Werte `steeringAssistMode` und `brakeAssistMode`. Die übrigen individuellen Werte sind im Live-Profil nachzulesen.

**Das signierte Ergebnis** (`signed-results-v1`, `resultProof`) bestätigt weder den Schalter noch die Fahrhilfen. Wer diese prüfen will, muss Konfiguration und Fahrerprofile während desselben Laufs separat erfassen. Sie werden dadurch nicht Teil der Signatur. Zusätzliche Felder in einer Ergebniszeile weist `verifyResult` zurück. [Signaturformat](#signaturformat)

## WLAN-Startampel per UDP-Unicast · 0.2.187

[Paketformat, Antworten und Fehlersuche](WLAN-STARTAMPEL.md) · [ESP32-Empfänger](ChostAmpel/ChostAmpel.ino)

Unter **Zeitnahme → WLAN-Startampel** (`/track-light`) speichert ihr eine Ziel-IP. Der C-Host sendet `prepare`, `red`, `yellow`, `green` und `off` an UDP-Port `5017`. Für den Farbtest muss der Empfänger zuerst `prepare` bestätigen.

```json
{"type":"chost.light","v":1,"boot":123,"seq":1,"color":"prepare","time":1800000000}
```

Der Empfänger antwortet von Port `5017` an IP und Quellport des Absenders. Übernehmt `boot` und `seq` aus dem jeweiligen Befehl. Sendet `stage: 3` nach erfolgreicher Übernahme oder `stage: 4` bei Fehler. Führt einen doppelt empfangenen Befehl nur einmal aus.

```json
{"type":"chost.ack","v":1,"boot":123,"seq":1,"stage":3}
```

**Neu in 0.2.188** · [Vier WLAN-Ziele für Ampeln und Displays mit Beispielen aus Race Monitor und Live Events](WLAN-UNICAST.md)

## Zeitnahme mit C-Host 0.2.187

Bei einem lokal eingestellten Automatikstart zeigt die externe Rennleitung weiter `configuration.race.mode = "race"`. Sobald alle anwesenden Fahrer bereit sind, beginnt die Startvorbereitung. Ein Fahrer genügt. Die Fahrzeugbestätigung bleibt erforderlich.

Lest vor einer Freigabe den aktuellen Zustand. Bei `canReady=false` sendet ihr kein `ready`. Wenn ihr etwa nur die Rundenzahl ändern wollt, lasst `mode` im Änderungsauftrag weg. Mit `mode: "race"` schaltet ihr auf manuelle Startfreigabe zurück. `mode: "automatic"` lässt sich nur lokal wählen.

## Zeitnahme mit C-Host 0.2.186

[Prüfstand auf dem C5](PRUEFSTAND.md) · [Browsermodul](chost-client.mjs) · [Vertrag N-016](N-016-BETREIBER-RENNLEITUNG.md)

Der Anschluss bleibt bei **chost-timing v2**. Das bisherige Browsermodul und das Backend-Beispiel bleiben kompatibel.

- **Rennen.** Die Startreihenfolge bleibt bis zur ersten gewerteten Runde bestehen. Eine Überfahrt mit `lap: 0` setzt die Messreferenz. Weder diese Überfahrt noch ein Wechsel von `trackPosition` zählt als Runde. Übernehmt die Platzierung aus dem bestätigten Ergebnis.
- **Training.** Die schnellste gewertete Einzelrunde einschließlich ihrer eigenen Strafe entscheidet. Bei Gleichstand zählt der Startplatz. Fahrer ohne gewertete Runde fehlen im Trainingsergebnis der externen Zeitnahme.
- **Korrekturen.** Ersetzt bei `lap-correction` die Messung mit der passenden `measurementId`. Zählt die Runde einmal. Für die Schlusswertung gilt `results[].position` aus dem letzten verifizierten Abschluss desselben Laufs. `bestMs` ist die schnellste reine Rundenzeit. Die gesamte Strafsumme gehört nicht auf diese Einzelzeit.
- **Zeitgrenzen.** Eine bestätigte Runde kann 1 bis 86.400.000 ms dauern. Der Host erfasst höchstens 1.024 Rundensätze je Fahrer.

Beispiel für das Training. Eine Runde mit 8.000 ms Fahrzeit und 500 ms Strafe zählt als 8.500 ms. Eine straflose Runde mit 8.300 ms ist schneller. Wer nur nach `bestMs` sortiert, kann die Reihenfolge vertauschen.

## Neu in 0.2.171

[Browsermodul](chost-client.mjs) · [Prüfstand auf dem C5](PRUEFSTAND.md) · [Vertrag N-016](N-016-BETREIBER-RENNLEITUNG.md)

### Was Hybrid Club anpassen muss

**Ab Firmware 0.2.171 meldet der C-Host auch externen Zeitnahmen `busy`.**
Damit Hybrid Club bei dieser Meldung automatisch wartet und die Lobby
öffnet, sobald der C-Host wieder bereit ist, genügen zwei Änderungen.

1. Das aktuelle [Browsermodul `chost-client.mjs`](chost-client.mjs) einbinden.
2. Beim Klick auf „Lobby öffnen“ den bisherigen Aufruf `await host.openLobby();`
   durch diese Zeile ersetzen.

```js
await host.openLobbyWhenReady();
```

`host` ist der bereits verbundene Client mit `race.control`. Ist der C-Host
bereit, öffnet er die Lobby sofort. Bei bestätigtem `503 busy` versucht das
Modul es auf derselben Verbindung standardmäßig bis zu 45 Sekunden lang erneut. Ein Klick
reicht. Hybrid Club braucht dafür weder eine eigene Wiederholungsschleife
noch einen neuen Verbindungsaufbau.

**`stop.abort()` ist optional.** Es wird nur für eine eigene Taste
[„Warten abbrechen“](#optional-warten-abbrechen) benötigt. Ohne diese
Taste genügt der Aufruf oben. Das automatische Warten gilt nur für das
Öffnen der Lobby. Startfreigabe und „Session wiederholen“ bleiben
eigene Aktionen.

**Nach Rennende** zeige „Auf Fahrer warten“ erst, wenn der C-Host die
offene Lobby bestätigt. Scheitert eine Abfrage nach `closeLobby()`,
muss [„Erneut versuchen“ den unterbrochenen Ablauf fortsetzen](#nach-rennende-die-lobby-wieder-öffnen).
Ein erneuter Verbindungsaufbau mit `timing.read` öffnet die Lobby nicht.

### Busy in der eigenen Oberfläche anzeigen

Hybrid Club steuert seine eigenen Tasten. Sperre „Lobby öffnen“, solange
der Aufruf läuft. Mit [`onBusy`](#optional-einen-wartehinweis-anzeigen)
kannst du beim ersten `503 busy` einen Wartehinweis anzeigen. Entferne ihn
bei Erfolg, Abbruch oder Fehler.

Für eine Anzeige schon **vor dem ersten Klick** liefert
`(await host.lobbyStatus()).busy` den aktuellen Stand. Im Live-Stream
gibt es dafür kein eigenes Ereignis. Solange `busy` wahr ist, kannst du
nach etwa einer Sekunde erneut abfragen. Sobald `busy` falsch und die
Lobby geschlossen ist, gib „Lobby öffnen“ wieder frei. Während
`openLobbyWhenReady()` läuft, übernimmt das Modul die weiteren Versuche.

**Pro C-Host darf sich deine Zeitnahme nur einmal für den Live-Betrieb
verbinden.** Halte genau einen `ChostClient` und einen Ereignisstrom für
dieses Gerät. Alle Ansichten teilen sich die Daten. Auch bei mehreren Tabs,
bei „Nochmal fahren“ und während `busy` gilt diese Regel.

| Aufgabe | So reagiert die Zeitnahme |
| --- | --- |
| Lobby öffnen | [`openLobbyWhenReady()`](#was-hybrid-club-anpassen-muss) wartet automatisch. `onBusy` und `signal` sind optional. |
| Manuellen Start freigeben | Lies `await host.state()`. Prüfe `lobbyOpen`, `canReady` und `hostReady`. Bei bereits erteilter Freigabe bleibt das Zurücknehmen möglich. |
| Versuch wiederholen | Prüfe `session-restart-v1` und `canRestart`. [`restartSession()`](#session-wiederholen) lässt die Lobby offen. Der C-Host speichert und überträgt den bisherigen Lauf. |
| Nach dem Schließen ist eine Abfrage fehlgeschlagen | [Lobbyzustand prüfen und den Versuch fortsetzen](#nach-rennende-die-lobby-wieder-öffnen). Erst nach bestätigter Öffnung auf Fahrer warten. |
| Verspätetes Ergebnis zuordnen | Ordne `endedSessionId` dem beendeten Messlauf zu. Für den nächsten Versuch warte auf die neue [`record.sessionId`](#laufzuordnung-nach-einem-lobby-neustart). |
| Archiv nachladen | Bei `archive_busy` später erneut lesen. Ein laufender Archivabruf hat eine eigene Sperre. |

Der C-Host schreibt Runden gebündelt und priorisiert das signierte
Ergebnis. Die Archivübertragung zu NanoTimer läuft im Hintergrund.
Die lokale Weboberfläche zeigt bei einer Startsperre „C-Host beschäftigt“
und gibt die betroffenen Tasten automatisch wieder frei. Eine externe
Zeitnahme setzt die Anzeige selbst um. Die Firmware wiederholt keinen
Startbefehl. Das [aktualisierte Browsermodul](chost-client.mjs) bietet
das automatische Warten ausschließlich für das Öffnen der Lobby an.

Die lokale Ansicht `/kiosk` zeigt für Museumsfahrer-Fahrplätze Tempo,
Runden, Bestzeit und Akku. Sie benötigt keine zusätzliche Anmeldung an
der externen Zeitnahme.

### Eine Live-Verbindung pro C-Host

1. Führe `connect()` einmal aus. Warte in allen Ansichten auf dasselbe
   Promise für den Verbindungsaufbau. Starte `followEvents()`
   genau einmal und verteile die empfangenen Daten an alle Anzeigen.
   Bei mehreren Tabs übernimmt ein Tab die Verbindung.
2. Nutze denselben Client für die Rennleitung und für `lobbyStatus()`.
   Öffne keinen zweiten Stream über `subscribe()` und starte keine
   parallele Abfrageschleife über `events()`. `followEvents()` übernimmt
   die Wiederverbindung nach einem Netzabbruch selbst.
3. Bei `busy` bleibt die Verbindung bestehen. `busy` in `lobbyStatus()`
   beschreibt die Startsperre. `room.busy` hat eine andere Bedeutung.
   [So lässt sich die Startsperre anzeigen.](#busy-in-der-eigenen-oberfläche-anzeigen)
4. Wenn die letzte Ansicht schließt, brich den Stream über sein
   `AbortSignal` ab und warte auf das Ende von `followEvents()`.
   Gib eine gehaltene Rennleitung mit `release()` frei. `release()`
   allein beendet den Stream nicht. `connectArchive()` baut eine reine
   Archivsitzung auf und ersetzt die Sitzung des Clients.

Die zwei HTTPS-Verbindungen auf Port 8443 sind für den Live-Stream
und einzelne Steueranfragen vorgesehen. Ein weiterer Stream kann die
Steueranfragen blockieren. Die Regel gilt für die Integration der
Zeitnahme. Die Carrera-Handys der Fahrer bleiben unabhängig davon verbunden.

## Schnelltest über IPv6 und HTTPS

Nimm die aktuelle `timingUrl` aus der [Hostliste](HOST-VERKNUEPFUNG.md)
und öffne im Browser am Standort den Pfad `/timing/v2/info` unter dieser
Adresse. In JavaScript liefert `new URL('/timing/v2/info', timingUrl).href`
den vollständigen Link. So sieht er für die Beispiel-IPv6 `2001:db8::1234` aus.

```text
https://2001-0db8-0000-0000-0000-0000-0000-1234.chosts.silentserver.eu:8443/timing/v2/info
```

Verwende für den Test die echte Adresse deines C-Hosts. HTTP 200 mit Geräte-JSON bestätigt die Verbindung.
[IPv6-Voraussetzungen und Fehlersuche](#direkter-https-zugriff-über-ipv6)

## So bekommt die Zeitnahme Daten vom C-Host

1. **Host finden.** Der Nutzer meldet sich in der Zeitnahme über SilentServer an. Das Backend ruft mit seinem Betreiberzertifikat die Hostliste des Nutzers ab. `hostId` identifiziert das Gerät, `timingUrl` liefert die Basisadresse für HTTPS. [Hostliste und Kontoanmeldung](HOST-VERKNUEPFUNG.md)
2. **Mit dem ESP verbinden.** Der Browser liest die Challenge direkt vom C-Host. Das Backend holt mit seinem Betreiberzertifikat die Sitzungsfreigabe (`grant`) für `timing.read`. Das Browsermodul verwendet sie, um die verschlüsselte Sitzung zum ESP zu öffnen. [Browserbeispiel](#browserbeispiel)
3. **Live-Daten lesen.** `ChostClient.followEvents()` liefert zuerst den aktuellen Rennstand und danach neue Ereignisse wie Rundenzeiten. Diese Daten gehen direkt vom ESP an den Browser. [Live-Kanal](#verschlüsselter-live-kanal-ab-0295)

[Gespeicherte Läufe vom C-Host lesen](#gespeicherte-läufe-vom-c-host-lesen)

Entwicklerdokumentation für den ESP32-C5. Der Anschluss verwendet
**chost-timing v2**. Geprüfter Stand dieser Anleitung ist C-Host **0.2.191**.
Die jeweiligen Mindestversionen stehen bei den Funktionen. Raumsteuerung ist ab Firmware **0.2.92**, die Umschaltung des ESP-Betriebsmodus ab **0.2.93** verfügbar.
Ab **0.2.95** kann der ESP32 Ereignisse über einen verschlüsselten Live-Kanal
direkt an die Zeitnahme senden. Ab **0.2.96** enthält jedes neue
Abschlussergebnis eine Prüfsumme und Gerätesignatur. Ab **0.2.97** können
Zeitnahmen eine Rundenzeit bereits vor der Flash-Bestätigung anzeigen.
Ab **0.2.98** sind Konto- und Autoname des Fake Hosts getrennt einstellbar.
Ab **0.2.110** gibt es [optionale Manufacturer Tags](#manufacturer-tags-ab-02110).

Ab **0.2.101** kann ein Eintrag in `positions` und der über `clients` abgerufene `profile` optional `pitLane: {kind, lane}` enthalten. `kind` ist 0 für keine Belegung, 1 für Annäherung und 2 für in der Boxengasse. `lane` ist der unveränderte ganzzahlige Spurwert der Carrera-App. Das Feld erscheint nach der ersten Meldung in dieser Verbindung.

Der C-Host verbindet die Carrera-App mit einer Zeitnahme, die im Browser läuft.
Die Betreiberfreigabe kommt von silentserver.eu. Messdaten und Rennleitungsbefehle
laufen verschlüsselt zwischen Browser und ESP32 im lokalen Netz. Zur Integration
gehören das Browsermodul, das Backend-Beispiel und ein eigenes Betreiberzertifikat
als kennwortgeschützte P12-Datei. [USB-Installer](https://silentserver.eu/chost/)

**Gemeinsam fahren** lässt sich sowohl auf den ESP32-Weboberflächen als auch
über die zertifizierte Schnittstelle steuern. Die Zeitnahme verbindet sich für
die gemeinsamen Messdaten mit dem eröffnenden Host. Eine gelbe Flagge wird als
Ereignis gemeldet. Gelbe Flagge und Rennabbruch lassen sich am Race Monitor auslösen.
[Gelbe Flagge und Neustartampel](#gelbe-flagge-und-neustartampel)

Die früheren Pfade geben HTTP 410 mit dem Fehlercode
`certified_connection_required` zurück. Der Freigabedienst und die
Zertifikatsverwaltung sind unter den folgenden Adressen erreichbar.

- [Öffentlicher Prüfschlüssel](https://silentserver.eu/chost/api/v1/operators/key)
- [Anmeldung und Hostliste per Betreiberzertifikat](HOST-VERKNUEPFUNG.md)
- [Freigaben per Betreiberzertifikat](https://silentserver.eu:47890/chost/api/v1/operators/grant)
- [Verwaltung der Betreiberzugänge](https://silentserver.eu/chost/operators/)

## Gespeicherte Läufe vom C-Host lesen

Seit Firmware **0.2.124** steht der authentifizierte Archivzugang über den
C-Host zur Verfügung. In 0.2.171 liest der ESP dafür die bereits synchronisierten
Läufe seines Geräts aus dem NanoTimer-Archiv auf SilentServer. Der Browser
verwendet den verschlüsselten Kanal zum ESP. Der Abruf erfordert, dass der
ESP das Archiv online erreicht. Für noch lokal gespeicherte Läufe steht
der [geschützte Dateiexport](#geschützte-laufdateien) zur Verfügung.
Prüfe in `GET /timing/v2/info` das Merkmal
`run-archive-v1` und `archiveAvailable: true`. Der Archivzugang funktioniert
auch im Standalone-Modus. `available` beschreibt die Live-Zeitnahme.
Nutze dafür bei Firmware 0.2.171 die lokale IPv4-HTTP-Adresse. Der
[HTTPS-Anschluss auf Port 8443](#direkter-https-zugriff-über-ipv6) bedient die
Live-Zeitnahme. Im Info-Ergebnis können die Archivmerkmale auch dort erscheinen.

Mit `connectArchive({sessionSeconds: 300})` fordert das Browsermodul eine
zertifizierte Sitzung für das Laufarchiv an. Die Sitzung kann 60 bis 900
Sekunden dauern. Das Betreiberbackend prüft den Benutzerzugriff auf das
Gerät und beantragt die Freigabe mit `actor: "chost-archive-reader"` und
ausschließlich `timing.read`. Der C-Host bestätigt in der Sitzung
`permissions: ["archive.read"]`. Die Freigabe an einen konkreten Host und
Browser erfolgt wie bei der zertifizierten Live-Verbindung. Ein am Host
gesetztes Kennwort gilt auch hier.

- `listArchive(cursor)` liefert bis zu 20 Läufe und `nextCursor`. Für die
  erste Seite bleibt das Argument leer. `nextCursor: null` zeigt das Ende an.
- `readArchive(runId, {signal})` liest den vollständigen Lauf über den
  verschlüsselten Archivkanal und liefert `data`, die Originalbytes `bytes`
  und `archiveId`. Das Modul prüft Geräte- und Laufkennung, Länge und
  SHA-256-Prüfsumme. Nennt die Firmware `archive_busy`, kann die
  Anwendung die Abfrage später wiederholen. `archive_offline` bezeichnet
  ein aus Sicht des ESP unerreichbares Archiv. `archive_rate_limited`
  verlangt eine Pause vor dem nächsten Versuch.

## Gelbe Flagge und Neustartampel

Im laufenden Rennen setzt du die Flagge über **Race Monitor → Gelbe Flagge**.
Mit **Gelbe Flagge aufheben** leitest du die Freigabe ein. In einem
Internetraum bedient der eröffnende Host die Flagge im Race Monitor.

Ab Firmware **0.2.133** kannst du bei leerer Lobby unter **Renneinstellungen →
Neustartampel nach gelber Flagge** die Ampel für die Freigabe einschalten und
speichern. Standardmäßig endet Gelb sofort. Mit eingeschalteter Neustartampel
zeigt der Race Monitor **Neustartampel läuft**. Die Carrera-App zeigt die
Ampel und Gelb endet bei Grün. Die Rennuhr läuft durch.

Die externe Rennleitung kann die Option mit
`configure({race: {yellowRestartLights: true}}, revision)` setzen.
`race.yellowMinimumMs` und `race.yellowMaximumMs` gelten für Start- und
Neustartampel. Die beiden Ampeln lassen sich separat einschalten.
Während der Neustartampel meldet das Ereignis `yellow-flag`
`active: true` und `restarting: true`. Bei Grün meldet es `active: false`.

### Gelbe Flagge über die externe Zeitnahme ab 0.2.139

`GET /timing/v2/info` meldet das Merkmal `yellow-flag-control-v1`. Der Befehl
erfordert `race.control`, die mit `acquire()` reservierte Rennleitung und
eine laufende Rennuhr auf dem eröffnenden C-Host. Verwende die
aktuelle `revision` und `sessionId` aus `state()` oder der letzten
Rennleitungsantwort.

```javascript
await host.setYellowFlag(true, revision, sessionId);

// Beim Aufheben genau eine Variante verwenden.
await host.setYellowFlag(false, revision, sessionId, {restartLights: true});
await host.setYellowFlag(false, revision, sessionId, {restartLights: false});
await host.setYellowFlag(false, revision, sessionId);
```

`restartLights: true` startet beim Aufheben die Neustartampel.
`restartLights: false` gibt das Rennen sofort frei. Ohne das Feld gilt
`race.yellowRestartLights`. Die Auswahl gilt für diesen Aufruf.

Die verschlüsselte Operation `control` erwartet `action: "yellow-flag"`,
`active` als Boolean, `expectedRevision` und `sessionId`. `restartLights`
ist ein optionaler Boolean ausschließlich beim Aufheben. Die Antwort und
`state()` liefern `yellowFlag`, `yellowRestarting` und `canSetYellowFlag`.
Ein erneutes Aufheben während der Ampel lässt sie weiterlaufen. Erneutes
Setzen währenddessen liefert `409 yellow_restart_in_progress`. Ohne laufende
Rennuhr liefert der Befehl `409 race_not_running`.

## Manufacturer Tags ab 0.2.110

Die Einstellung **Betriebsmodus → Manufacturer Tags verwenden** ist ab Werk aus.
`GET /timing/v2/info` meldet die Unterstützung als `manufacturer-tags-v1`
in `features` und den aktiven Zustand als `manufacturerTags`.
Die Einstellung wird am Gerät gespeichert und beim nächsten Start übernommen.

Bei aktivierten Tags steht die erzeugte Fahrzeugkennung in den bisherigen
Feldern `driver.mac` für Live-Daten, Runden und signierte Ergebnisse sowie
in `selectedVehicle.address` und `values[].address` für Clientdetails.
`driver.mac` und die Bluetooth-Zeitschleife nutzen zwölf große Hexadezimalzeichen
am Stück. Die Adressen in den Clientdetails behalten die Doppelpunkte.
Die Fahrer-ID bleibt als Zuordnungsschlüssel verfügbar.

Der ESP verwendet den längsten passenden Adressblock der IEEE-Register
MA-L, MA-M und MA-S und die UUID des Carrera-Fahrers. Alle Fahrzeuge
desselben registrierten Herstellers ergeben für einen Fahrer dieselbe Kennung.
Der registrierte Hersteller kann der Lieferant des Funkmoduls sein.
Für unbekannte Blöcke nutzt der ESP eine gemeinsame Ersatzkennung als
Herstellerwert. Bis ein Fahrzeug gemeldet wird, bleibt das Adressfeld leer.
[IEEE-Adressregister](https://standards.ieee.org/products-programs/regauth/)

Die Wiederherstellung über die Schnittstelle zeigt nur Journalabschnitte aus
der aktiven Tag-Einstellung. Bereits ausgestellte Ergebnisnachweise bleiben
mit ihren ursprünglichen Daten und Signaturen gültig.

## Betreiberpaket und Datenweg

Der Betreiber bekommt eine individuelle, kennwortgeschützte **PKCS#12-Datei
mit Endung `.p12`**, ihr getrennt übermitteltes Kennwort und diese Anleitung
mit `chost-client.mjs`. Die Datei enthält sein Clientzertifikat, seinen privaten
Schlüssel und gegebenenfalls die Ausstellerkette. Sie gehört ausschließlich
auf sein Backend, außerhalb öffentlich erreichbarer Ordner. Browser, Fahrer
und ESP32 bekommen weder die Datei noch das Kennwort.

Zur Zulassung gehören Betreiberkennung, genaue HTTPS-Webseitenursprünge,
erlaubte Rechte und Zertifikatslaufzeit. `https://zeitnahme.example` ist hier
eine Beispieladresse, keine bereits registrierte Zeitnahme. Ein Ursprung
besteht aus Protokoll, Hostname und gegebenenfalls Port, ohne Pfad/Platzhalter.

**Langfristiger Zugang:** Die Betreiberzulassung bleibt bis zur Sperrung aktiv.
Neue und über die Verwaltung erneuerte Betreiberzertifikate gelten zehn
Kalenderjahre einschließlich Schaltjahren. Die ausstellende CA wurde mit
demselben Schlüssel bis 15. November 2046 verlängert; vorhandene Zugänge
bleiben gültig. Ausstellungen über das CA-Ablaufdatum hinaus werden abgewiesen.
Die Umsetzung ist im Serverstand `be37303` bestätigt. Bereits ausgestellte
Zertifikate werden dadurch nicht automatisch verlängert. Kurze Testzertifikate
sind keine Vorgabe für produktive Betreiber. Die 60-Sekunden-Aufbau-Freigabe
betrifft nur den einzelnen Verbindungsaufbau; die Anwendung fordert sie mit
dem langfristigen Zertifikat automatisch an, ohne neue Betreiberregistrierung.

### Anbieter anlegen und direkt verbinden

Der Administrator wählt in der Verwaltung **Anbieter hinzufügen**, gibt nur
seinen Namen ein und wählt **Nur Zeitnahme** oder **Auch Rennleitung**.
Anschließend lädt er das zehn Jahre gültige geschützte P12 herunter und gibt
Paket und automatisch erzeugtes Kennwort getrennt an den Anbieter weiter.
Mit Ausstellung ist der Anbieter zugelassen. Keine Anfrage-Datei, vorherige
Verbindungsregistrierung oder zusätzliche Freigabeschaltfläche notwendig.

Das Betreiberbackend verwendet das P12 sofort am Grantendpunkt:

`POST https://silentserver.eu:47890/chost/api/v1/operators/grant`

Jede Anfrage nennt den tatsächlichen exakten HTTPS-Ursprung der eigenen
Browseranwendung. Der Dienst prüft diesen Wert streng und bindet ihn an den
signierten Grant. Bei neu per Name zugelassenen Anbietern ist keine zusätzliche
serverseitige Herkunfts-Whitelist erforderlich: Das echte mTLS-Zertifikat
bestimmt den Betreiber. Sein Backend verantwortet seine eigenen Webseiten,
Benutzersitzungen und deren Rennleitungsrechte. Die lokale Prüfung von
`allowedOrigins` in `backend-example.php` schützt das eigene Backend und ist
kein zusätzlicher Freigabeschritt in unserer Verwaltung.

Nur exakte HTTPS-Ursprünge verwenden: keine Pfade, Wildcards, Zugangsdaten
oder abschließenden Schrägstriche. Adressen nicht aus Anzeigenamen ableiten.
Die Zertifikatszulassung behauptet keine Domaininhaberprüfung. Vorher explizit
abgelehnte Einzelherkünfte sowie Zertifikats- und Anbietersperren bleiben wirksam.
Historische Integrationen mit bewusst festgelegten Herkunftslisten behalten
ihre Einschränkungen; der eingeschränkte Prüfbetreiber gehört dazu.

Die öffentliche Begleitdatei `chost-operator-access` enthält die tatsächliche
Grantadresse, Rechte, Zertifikat, öffentliche Kette und Prüfschlüssel. Sie
enthält weder Paketkennwort noch private Schlüssel. Ein eventuell vorhandenes
`registrationUrl` ist für neue Integrationen keine Einrichtungsabhängigkeit.
Die frühere Herkunftsabfrage ist nur noch ein optionaler, rein lesender
Anschluss; diese Anleitung und der Referenzclient benötigen ihn nicht.

Beim Erneuern über die Verwaltung entstehen ein neues Schlüsselpaar und ein
neues Paketkennwort. Der ausgewählte alte Zugang wird nach erfolgreicher
Ausstellung gesperrt; das Backend muss auf die neue Datei umgestellt werden.
Ein Anbieter mit eigenem Schlüssel stimmt eine erneute Ausgabe aus seiner
öffentlichen Zertifikatsanfrage ausdrücklich ab. Das war der Weg des hier
beschriebenen Integrationsprüfbetreibers, kein normaler Verwaltungsschritt.

### Verbindung am Standort

1. ESP32 und Carrera-Handys bleiben im Haus-WLAN. Der Benutzer wählt am ESP
   den Betriebsmodus **Externe Zeitnahme**. In der Zeitnahme wählt er
   seinen C-Host aus der [Kontoliste](HOST-VERKNUEPFUNG.md) für
   [HTTPS](#direkter-https-zugriff-über-ipv6). Alternativ kann er eine
   lokale HTTP-Adresse wie `http://chost-beispiel.local` eingeben.
2. Die über HTTPS geladene Zeitnahme prüft die signierte Geräteanfrage und
   vergleicht den bestätigten Geräteschlüssel.
3. Ihr Backend prüft Benutzersitzung, Anfrageschutz und Rennleitungsrolle.
   Mit der `.p12` authentifiziert es sich durch gegenseitige Zertifikatsprüfung
   am Freigabedienst auf silentserver.eu.
4. Der Browser erhält eine signierte Freigabe für genau diesen ESP32,
   Browser-Schlüssel, Ursprung und Benutzer. Er baut damit den verschlüsselten
   lokalen Kanal auf. Ein aktiviertes Hostkennwort wird zusätzlich verlangt.
5. Rundendaten und Steuerbefehle laufen danach **direkt lokal** zwischen Browser
   und ESP32. Der Freigabedienst bekommt keine Fahrdaten oder Rennleitungsbefehle.

Der ESP erzeugt seine Geräteidentität selbst. Es gibt keine individuelle
Werksvorbereitung und keinen Kopplungscode. Den öffentlichen Prüfschlüssel des
Freigabedienstes lädt er über zertifikatsgeprüftes HTTPS und speichert ihn lokal.
Ohne gültigen Prüfschlüssel bleibt der Anschluss geschlossen.

Neue Sitzungen benötigen Internet für die Betreiberfreigabe. Eine bestehende
lokale Sitzung kann ohne den Dienst weiterlaufen. Der Abbruch oder das Neuladen
der Webseite beendet kein Rennen. Bei gemeinsamem Fahren verbindet sich die
Zeitnahme mit dem raumerstellenden Host. Standalone und MRC haben andere Ausgaben.

### Direkter HTTPS-Zugriff über IPv6

Seit Firmware **0.2.168** ist die zertifizierte Live-Zeitnahme zusätzlich über
HTTPS erreichbar. Verwende die bestätigte `timingUrl` aus der
[Hostliste](HOST-VERKNUEPFUNG.md) als vollständige Basis-URL für
`new ChostClient({host: timingUrl, …})`, einschließlich `https://` und Port
`8443`. Der DNS-Name unter `chosts.silentserver.eu` kodiert die globale
WLAN-IPv6 des ESP in acht vierstelligen Hexgruppen mit Bindestrichen. Der
Name ist durch das auf dem ESP bereitgestellte Wildcard-Zertifikat abgedeckt.
Bei einem Adresswechsel die Hostliste neu abrufen. Für die dauerhafte
Hostzuordnung eignet sich `hostId`.

SilentServer liefert den Namen und das Zertifikat. Messdaten und Steuerbefehle
laufen direkt zwischen Browser und ESP. Der C-Host akzeptiert HTTPS-Verbindungen
vom selben IPv6-Netzpräfix (/64). Der Client braucht eine nutzbare IPv6-Adresse
und DNS-Auflösung im Heimnetz. Manche lokale Resolver lassen für den
öffentlichen Namen Antworten aus dem eigenen Netzpräfix weg. Wenn der Browser
den Namen nicht auflöst, lassen sich die `AAAA`- und `HTTPS`-Antworten des
lokalen Resolvers und des öffentlichen DNS vergleichen. Manche Resolver
liefern eine der Antworten, die andere kann fehlen. Ein ausgegebener
Link bestätigt den Geräte-Check-in und die Bereitschaft des HTTPS-Anschlusses.
Ob der Browser den Host erreicht, zeigt erst die Anfrage an das Gerät.

- Zum Testen `/timing/v2/info` im Browser an die URL anhängen. HTTP 200 mit
  Geräte-JSON bestätigt DNS, IPv6 und TLS. `available` und die
  Verfügbarkeitsflags im JSON prüfen, bevor die zertifizierte Sitzung beginnt.
- Die Startseite `/` antwortet auf Port 8443 leer mit HTTP 400. Die
  Geräteoberfläche und der [Laufarchivabruf](#gespeicherte-läufe-vom-c-host-lesen)
  verwenden bei dieser Firmware die lokale HTTP-Adresse.
- Der C5 bedient höchstens zwei gleichzeitige HTTPS-Verbindungen. Ein offener
  Ereignisstream belegt eine davon. Teile [einen Stream pro C-Host](#eine-live-verbindung-pro-c-host)
  zwischen allen Rennansichten.
- Das Referenzmodul setzt auf ESP-Anfragen `targetAddressSpace: 'local'`.
  Falls ein Browser die global adressierte HTTPS-Verbindung dadurch abweist,
  übergib für diesen Host eine `fetch`-Funktion ohne diese Vorgabe. Für die
  lokale HTTP-Adresse behält das Modul sein bisheriges Verhalten.

```javascript
const timingOrigin = new URL(timingUrl).origin;
const fetchTiming = (url, options) => {
  const request = {...options};
  if (new URL(url).origin === timingOrigin) delete request.targetAddressSpace;
  return fetch(url, request);
};
// fetch: fetchTiming zusätzlich zu host, issueGrant und approveDevice setzen.
```

## Schutz und Grenzen

- Die `.p12` bleibt im Backend. Der Browser besitzt nur eine begrenzte
  Aufbau-Freigabe und flüchtige Sitzungsschlüssel. Kopieren der Freigabe allein
  reicht ohne den passenden Browserschlüssel nicht zum Zugriff.
- Die lokale Übertragung ist zusätzlich mit AES-256-GCM verschlüsselt und
  authentifiziert. Origin-Prüfung allein ist kein Zugangsschutz.
- Der erste Gerätevergleich braucht ein vertrauenswürdiges Hausnetz oder einen
  unabhängigen Vergleich der Gerätekennung. Die selbst erzeugte Identität ist
  keine Hersteller-Hardwarebescheinigung. Geänderte Geräteschlüssel niemals
  stillschweigend übernehmen.
- **Die lokale Eigentümeroberfläche ist ohne Hostkennwort im Hausnetz offen.**
  Die Betreiberfreigabe schützt die externe Schnittstelle. Zum Schutz auch der
  Eigentümeroberfläche das optionale Hostkennwort aktivieren.
- Betreiber müssen ihre Benutzer und Steuerrollen prüfen. Ein öffentlicher
  Endpunkt, der jedem Besucher ungeprüft Steuerfreigaben verschafft, erfüllt
  diesen Schutz nicht. Berechtigte Betreiber können Daten weitergeben; das
  Zertifikat ist kein Kopierschutz gegen den Betreiber selbst.
- Serverseitige Sperren verhindern neue Freigaben. Bestehende lokale Sitzungen
  laufen bis Ablauf oder lokalem Widerruf weiter. Keine sofortige Sperrwirkung
  ohne Internet versprechen. Grants, Kennwörter und Schlüssel nicht protokollieren.

## Rechte und Grenzen

| Eigenschaft | Regel |
| --- | --- |
| `timing.read` | Für jede Sitzung erforderlich, erlaubt Messdaten/Zustände |
| `race.control` | Zusätzlich, erlaubt bestätigte Rennleitungsbefehle |
| Carrera-Fahrer | Höchstens 16; nacheinander beitreten |
| Externe Ansichten | Gerätekapazität bis zu vier Leser. Jede Zeitnahme teilt eine Live-Verbindung pro C-Host über alle Ansichten. |
| Externe Rennleitung | Eine schreibende Reservierung, 15 Sekunden |
| Geräteanfrage | Nach monotoner Geräteuhr 60 Sekunden gültig, einmalig |
| Aufbau-Freigabe | Höchstens 60 Sekunden gültig |
| Lokale Sitzung | 60 bis 43200 Sekunden, zusätzlich 180 Sekunden Untätigkeitsgrenze |
| Abruf | Richtwert 250 Millisekunden; eine laufende Anfrage je Sitzung |
| Seiten | Bis 32 Ereignisse oder 8 Clientdetail-Einträge |

Gültige Anfragen halten die eigene Rennleitungsreservierung aufrecht. Nach
Ablauf erneut `acquire` verwenden. Lesen erfordert keine Reservierung. Die lokale
Eigentümerbedienung bleibt maßgeblich und kann die Konfigurationsrevision ändern.

Der Referenzclient speichert Browserkennung, Verbindungszähler und bestätigten
Geräteschlüssel in `sessionStorage`, keine Grants oder Verschlüsselungsschlüssel.
Nach Neuladen wird frisch angemeldet; der höhere Zähler ersetzt die alte
Verbindung desselben Tabs. Alternativ `storage`, `clientId` und `generation`
selbst verwalten. `sessionStorage` koordiniert verschiedene Tabs nicht.
Lege deshalb einen Tab fest, der die Verbindung hält und die Daten
weitergibt. Verwaiste Verbindungen können bis zu drei Minuten lang
einen Leserplatz belegen.

## Browserbeispiel

`chost-client.mjs` benötigt keine zusätzliche Bibliothek. Web Crypto erfordert
eine sichere Webseite. Edge/Chrome können eine lokale Netzwerkberechtigung
anfragen; diese muss der Benutzer erlauben. Browser unterstützen lokale
HTTP-Geräte von HTTPS-Seiten unterschiedlich. Ein öffentlicher Datenproxy ist
nicht Bestandteil dieses Verfahrens.

Das Beispiel setzt die [Kontoanmeldung und Hostauswahl](HOST-VERKNUEPFUNG.md)
voraus. `selectedHostId` ist die Auswahl des Nutzers, `session` der zugehörige
`AbortController`. Die Routen `/integration/chost/hosts` und
`/integration/chost/grant` stellt euer Backend bereit. Für eine reine Anzeige
genügt `timing.read`. Fordert `race.control` nur für berechtigte Rennleiter an.

```javascript
import {ChostClient} from './chost-client.mjs';
import {timingAddress} from './timing-address.mjs';

const timingUrl = await timingAddress(selectedHostId, session.signal);
const host = new ChostClient({
  host: timingUrl,
  issueGrant: async request => {
    // Eigener Backend-Endpunkt: Anmeldung, Anfrageschutz und Steuerrolle prüfen.
    const response = await fetch('/integration/chost/grant', {
      method: 'POST', credentials: 'same-origin', signal: session.signal,
      headers: {'Content-Type': 'application/json', 'X-CSRF-Token': csrfToken},
      body: JSON.stringify(request)
    });
    if (!response.ok) throw Error('Betreiberfreigabe abgelehnt');
    return response.json();
  },
  approveDevice: async device => confirm(
    `Mit ${device.name} verbinden? Gerätekennung: ${device.deviceKeyId}`),
  password: async () => readPasswordFromOwnDialog()
});

await host.connect({permissions: ['timing.read', 'race.control']});
await host.followEvents({
  signal: session.signal,
  onSnapshot: applySnapshot,
  onLapPreview: ({id, record}) => showPendingLap(id, record),
  onBatch: batch => {
    for (const event of batch.events) applyRecordOnce(batch.bootId, event);
    if (batch.positions) replaceCurrentPositions(batch.positions);
  },
  onGap: gap => reportTimingGap(gap.reason, gap.durableRecovered)
});
// Beim Schließen der letzten Ansicht oder Kontoabmeldung session.abort() aufrufen.
```

Das Beispiel setzt `csrfToken` aus eurer Sitzung voraus. Die Anzeigen-,
Dialog- und Buchungsfunktionen stellt ihr selbst bereit. `applyRecordOnce` prüft die [Laufzuordnung](#laufzuordnung-nach-einem-lobby-neustart)
vor Änderungen an der laufenden Ansicht. Ein vorher geprüfter `deviceKeyId` kann den Bestätigungsdialog
ersetzen. Transportwiederholungen erfolgen mit exakt derselben Anfrage über
`retryPending()`. Keine neue Sequenz senden, solange die vorige unbestätigt ist.
Nach Neuaufbau zuerst den ESP-Zustand lesen. Einen bereits ausgelösten Bedienbefehl nur nach Abgleich des Zustands erneut senden.

`backend-example.php` zeigt lediglich eine Integrationsfunktion für PHP/cURL,
keinen öffentlich startbaren Dienst und keine vorgeschriebene Backendtechnik.
Freigabe-URL und Zertifikatspfad werden serverseitig konfiguriert. Ohne echten
Zertifikatsdienst ist das Beispiel kein fertiger Betreiberanschluss.

## Anschlüsse und Verschlüsselung

| Methode/Pfad | Inhalt |
| --- | --- |
| `GET /timing/v2/info` | Öffentliche Geräte-/Verfügbarkeitsinformationen |
| `GET /timing/v2/challenge` | Signierte einmalige Geräteanfrage |
| `POST /timing/v2/connect` | JSON mit `grant` und verschlüsseltem `proof` |
| `POST /timing/v2/rpc` | Verschlüsselter Körper, `Content-Type: application/jose` |
| `POST /timing/v2/stream` | Verschlüsselter Live-Kanal nach `subscribe` |
| `GET /timing/v2/challenge?purpose=archive` | Einmalige Geräteanfrage für einen Archiv-Grant, über IPv4-HTTP |
| `POST /timing/v2/archive` | Verschlüsselter Archivtransfer nach `archive-open`, über IPv4-HTTP |
| `OPTIONS` auf einem unterstützten Pfad | Browser-Vorabfrage ohne Datenfreigabe |

Keine Kennwörter/Grants in URLs oder Cookies. `Origin` muss dem zugelassenen
HTTPS-Ursprung entsprechen. Antworten werden nicht zwischengespeichert.
`info` enthält `protocol`, `version`, `firmware`, `deviceId`, `deviceKeyId`,
`bootId`, `name`, `identityKey`, `issuerConfigured`, `issuerKid`,
`authentication` (`none`/`password`), `available`, `features`, `limits` und
`legacyAccess:false`. Ab 0.2.93 liefert `ipAddress` die aktuelle IPv4-Adresse
im verbundenen WLAN oder `null`, wenn keine Stationsadresse vorliegt.
`operatingMode` enthält den aktiven Betriebsmodus. Diese Angaben bestätigen
keine aktive Fahrzeugverbindung.

Der mitgelieferte [N-016-Vertrag](N-016-BETREIBER-RENNLEITUNG.md) definiert
alle signierten Felder, Ausstellerkennung und Schlüsselableitung. Kurzprofil:

- Gerätesignaturen und Freigaben: JWS Compact, ES256, 64 Byte `R || S`.
  JWK haben genau `kty:"EC"`, `crv:"P-256"`, `x`, `y`.
  Geräte-Schlüsselkennung ist der JWK-Thumbprint nach RFC 7638.
- P-256-ECDH, getrennte Richtungsschlüssel mit Concat KDF nach RFC 7518.
  AlgorithmID `A256GCM`, PartyUInfo `chost-timing-v2:request:<nonce>` bzw.
  `chost-timing-v2:response:<nonce>`, PartyVInfo
  `<deviceId>:<bootId>:<Basis64url-SHA256 der unveränderten Grant-JWS>`.
- JWE Compact: `alg:"dir"`, `enc:"A256GCM"`, `kid:<Grant-jti>`,
  `chost_seq:<dezimaler String>`, `chost_direction:"request"|"response"`.
  Sequenz 0 für Verbindungsbeweis, danach streng aufsteigend ab 1.
- Initialisierungsvektor: vier Nullbytes und der 64-Bit-Sequenzwert Big-Endian.
  Authentifizierte Zusatzinformation ist der kodierte geschützte JWE-Header.
  Jede Sequenz hat pro Richtungsschlüssel genau einen Inhalt. Wiederholungen
  liefern dieselbe gespeicherte verschlüsselte Antwort.

Verbindungsbeweis, `password` nur bei aktivem Hostkennwort:

```json
{"clientId":"<32 kleine Hexzeichen>","connectionGeneration":"1","password":"..."}
```

Entschlüsselte Folgeanfrage:

```json
{"operation":"director","arguments":{}}
```

Die Antwort enthält `protocol:"chost-timing"`, `version:2`, `status`, `bootId`,
`clockMs` und operationsabhängige Daten. Eine erfolgreiche verschlüsselte
HTTP-Antwort hat 200; der innere `status` bezeichnet den Anwendungsstatus.
Unverschlüsselte Transportfehler enthalten nur Fehlerkennung und Status.

Die Browser-`clientId` ist eine zufällige Zeichenfolge. Eine Carrera-`clientId`
ist eine lokale Zahl.

## Laufzuordnung nach einem Lobby-Neustart

| Kennung | Herkunft und Verwendung |
| --- | --- |
| `raceId` der Zeitnahme | Die Anwendung erzeugt ihre eigene Kennung für den Eintrag in ihrer Oberfläche oder Datenbank, etwa die UUID im RaceClub. Sie speichert die Zuordnung zum bestätigten C-Host-Messlauf bei sich. |
| `sessionId` aus `POST /timing/v2/connect` | Kennung der verschlüsselten Verbindung. Sie entspricht der `jti` des Grants und wird als `kid` im RPC-Kanal verwendet. |
| `sessionId` aus `director` bzw. `state()`, `acquire()` und `ready()` | Rennleitungskennung aus interner Bootnummer und Rennzähler, etwa `19af-7`. Sie gehört zusammen mit `expectedRevision` zu `ready`, `finish` und der Gelben Flagge. |
| `revision` aus der Rennleitung | Fingerabdruck der Konfiguration. Zwei Läufe mit gleichen Einstellungen können dieselbe Revision haben. |
| `record.sessionId` aus dem Ereigniskanal | Vom C-Host beim Laden des Laufs erzeugte Messlauf-ID mit 32 Hexzeichen. Sie steht bereits in der äußeren Meldung `type: "race-state"` mit `data.state: "loading"` und später in den dauerhaften Runden- und Ergebnisrecords. In `history` und `recover` steht der Record direkt in der Ereignisliste. |
| `bootId` der Timing-v2-Schnittstelle | Kennung des ESP-Starts, die unter anderem im Snapshot, in Ereignisseiten und im signierten Ergebnisnachweis steht. Sie begrenzt die Gültigkeit des Live-Cursors. Die interne Bootnummer der Rennleitung hat ein eigenes Format. |
| `runId` und `archiveId` der Archivschnittstelle | `runId` adressiert den gespeicherten Lauf in `readArchive(runId)`. Beim normalen, auf demselben C-Host aufgezeichneten Lauf stammen `runId` und `record.sessionId` aus derselben Lauf-UUID ohne Bindestriche. `archiveId` bezeichnet den zugehörigen Archiveintrag und kommt aus dem Archiv. |

Ab 0.2.171 bestätigt `restartSession()` mit `endedSessionId` die
Messlauf-ID des beendeten Versuchs. Die neue Messlauf-ID kommt mit dem
folgenden Start. Bei älterer Firmware und anderen Abschlusswegen bleibt
die Zuordnung über die Live-Meldung erforderlich. Auch `snapshot.sessionId` kann unmittelbar nach dem Start
noch zum alten Lauf gehören. Der Snapshot übernimmt diese ID aus dem Stand
des dauerhaften Journals.

1. Bei **Nochmal fahren** die bereits bestätigte Messlauf-ID des alten Laufs
   festhalten, falls sie bekannt ist. Die aktuelle Ergebnisansicht auf
   **Warten** setzen. Beim Schließen der lokalen Lobby bzw. bei `finish()`
   weiter die Rennleitungskennung aus `state()` für den Steuerungsablauf nutzen.
2. Nach dem Schließen bzw. Beenden und vor dem nächsten Start einen aktuellen
   Snapshot für den Ausgangscursor nehmen. Bei einer laufenden Subscription
   kann die Anwendung stattdessen ihren Live-Cursor an diesem Übergang als
   Ausgangspunkt festhalten. Den Stream vor dem Start lesen.
3. Den neuen Messlauf an einer danach beobachteten Live-Meldung mit
   `event.source === "live"`, `record.type === "race-state"` und
   `record.data.state === "loading"` erkennen. Auch `"running"` kann ihn
   bestätigen, wenn die Meldung eindeutig zum neuen Start gehört. Die ID
   muss 32 Hexzeichen haben und sich von der bekannten alten Messlauf-ID
   unterscheiden. Mit dem bestätigten Gerät und `batch.bootId` speichern.
   `host-ready` und eine neue Lobby allein bestätigen keine neue Messlauf-ID.
   So lässt sich auch ein neuer Lauf verfolgen, den die Carrera-App in
   derselben Lobby startet.
4. Eine Runde oder einen Abschluss für die aktuelle Ansicht nur anwenden,
   wenn sie zu diesem Gerät, Boot und dieser Messlauf-ID gehören. Andere
   Records können dem passenden früheren Lauf zugeordnet werden. Solange
   die neue ID fehlt, bleibt die Ansicht auf **Warten**. Ein frisch
   empfangenes Ergebnis oder eine höhere Sequenz allein genügt nicht.
   Bei Abschlüssen `type: "session"` und äußerem `state: "finished"`
   prüfen. Bei direkter Abfrage prüft `host.verifyResult(record, {bootId})`
   die Signatur und die erwartete Bootkennung. Die höchste gültig signierte
   Sequenz **innerhalb desselben Messlaufs** gewinnt. [Ergebnisprüfung](#signierte-abschlussergebnisse-ab-0296)
5. Bei einer Wiederverbindung mit demselben Boot den bestätigten Messlauf und
   Cursor beibehalten. Bei einem neuen Boot die aktuelle Zuordnung neu
   bestätigen. Ist die Startmeldung durch eine Lücke verloren gegangen,
   bleibt die Ansicht auf **Warten**, bis ein neuer Live-Zustand den Lauf
   eindeutig bestätigt. Nachgelieferte Endergebnisse dürfen weiterhin in die
   Historie.

Beispiel mit verkürzten IDs. Die Zeitnahme zeigt nach **Nochmal fahren**
zunächst **Warten**. `race-state/loading` meldet Messlauf B. Danach kommt
`session/finished` für A mit Sequenz 18. Dieser Abschluss aktualisiert nur
die Historie von A. Erst `session/finished` für B mit Sequenz 19 und gültiger
Signatur beendet die aktuelle Anzeige.

## Lesen, Live-Daten und Wiederaufnahme

### Verschlüsselter Live-Kanal ab 0.2.95

`GET /timing/v2/info` meldet `event-stream-v1` unter `features`. Das
Browsermodul öffnet den Kanal nach der bestehenden Zertifikatsfreigabe. Der
ESP sendet neu eingegangene Ereignisse und geänderte Positionen direkt im
lokalen Netz. Ein offener Kanal lässt die Befehle der Rennleitung parallel zu.

`followEvents({signal,onSnapshot,onBatch,onGap,resume?})` liest zuerst den
aktuellen Stand und ruft bei neuen Daten `onBatch` auf. Alle drei Rückrufe sind
erforderlich. Bei einem kurzen Netzabbruch verbindet sich das Modul erneut
ab dem zuletzt erfolgreich verarbeiteten Cursor. Es holt bei einem
abgelaufenen Live-Cursor noch verfügbare dauerhafte Messungen derselben Bootkennung
über `history` oder `recover` nach und ersetzt dann den Live-Zustand aus einem
neuen Snapshot. Nachgeholte Pakete haben `recovered:true`. Sie enthalten
`events` und `bootId`, aber keinen Live-Cursor oder Positionen. `onGap` meldet
den Grund und ob die dauerhaften Werte vollständig nachgeholt werden konnten.
Nach einem ESP-Neustart wird der neue Stand geladen. Die Anwendung kann einen
noch gespeicherten älteren Lauf separat mit `recover` anhand seiner
`sessionId` abrufen. Mit `resume` kann sie auch einen bereits angewendeten
Stand weiterführen. Dafür speichert sie `bootId`, `cursor` und gegebenenfalls
`positionRevision` aus einem vollständig verarbeiteten Snapshot oder Live-Paket.

`subscribe(cursor,{positionRevision,signal})` liefert die entschlüsselten
Live-Pakete als asynchronen Iterator für Integrationen mit eigener
Wiederverbindungslogik. Bestehende Integrationen können weiter `events`
abrufen. Dieser Abruf funktioniert auch auf Firmware vor 0.2.95.

#### Protokoll für eigene Clients

1. Nach zertifiziertem Verbindungsaufbau `snapshot` aufrufen. Der verschlüsselte
   Vorgang `subscribe` mit `{bootId,cursor,positionRevision?}` liefert ein
   `subscription`-Feld (16 zufällige Byte) und `streamKey` (32 zufällige Byte),
   beide ungepolstert Base64url-kodiert. Das Ticket ist 15 Sekunden nutzbar
   und für genau einen Kanal derselben Ursprungssitzung gültig.
2. `POST /timing/v2/stream` mit `Content-Type: application/json` und
   `{subscription,proof}` ausführen. `proof` ist ein kompaktes JWE über
   `{"action":"open"}`, mit demselben AES-GCM-Format wie der RPC. Verwende den
   Kanalschlüssel, `kid=subscription`, `chost_seq="0"` und
   `chost_direction="stream-open"`. Die Browser-Herkunft muss der Freigabe
   entsprechen. Der Kanalschlüssel bleibt im Browser und ESP.
3. Bei HTTP 200 liefert der ESP `application/x-chost-stream`. Jeder Rahmen
   ist ein separates kompaktes JWE mit abschließendem LF. Sequenzen beginnen
   bei 1 und steigen lückenlos, `kid=subscription` und `chost_direction="stream"`.
   Die Nonce ist wie beim RPC aus der Sequenz abgeleitet. Für jeden neuen Kanal
   gibt es einen neuen Schlüssel. Die Sequenz ist vom RPC-Zähler unabhängig.
4. `kind:"events"` enthält dasselbe Datenformat wie `events`. Bei Ruhe kommt
   spätestens etwa alle zehn Sekunden ein `kind:"heartbeat"` mit Gerätezeit.
   Ein `kind:"end"` enthält Status und Fehlergrund, etwa
   `live_cursor_expired`. Prüfe Authentifizierung, Sequenz und Bootkennung
   vor der Übernahme und speichere den Cursor nach vollständiger Verarbeitung.

Der ESP hält maximal einen Kanal je zertifizierter Sitzung. Bis zu vier
zertifizierte Sitzungen teilen sich das Lesekontingent. Ein nicht mehr lesender
Empfänger wird getrennt, damit die Rennleitung weiterarbeitet.

### Schnelle Rundenanzeige ab 0.2.97

Setze `onLapPreview` optional bei `followEvents()` oder `subscribe()`, um die
erfasste Rundenzeit vor dem Schreiben in den Flash anzuzeigen. Verwende
`onLapPreview({id, record})` für die vorläufige Anzeige. Ein Aufruf mit
`record:null` entfernt den Eintrag nach seiner Bestätigung in `onBatch`
oder beim Schließen und Wiederverbinden des Ereigniskanals.

In `onBatch` bleibt die bestätigte Rundenmeldung die Grundlage für Zählung,
Auswertung und Archiv. Sie trägt dieselbe `id` wie ihre vorläufige Meldung.
Bei `lap-correction` verweist `measurementId` auf die ursprüngliche Runde.
Das Browsermodul liefert vorläufige Runden ausschließlich an `onLapPreview`
und unterdrückt doppelte und verspätete Vorschauen. Der signierte
Laufabschluss wird wie gewohnt in `onBatch` ausgeliefert. Bestehende
Integrationen erhalten die bestätigten Ereignisse über den bisherigen Weg.

Eigene Clients können bei `event-stream-v1` und `lap-preview-v1` in
`info.features` das verschlüsselte `subscribe` um `lapPreview:true` ergänzen.
Dann liefert der ESP zusätzlich `kind:"lap-preview"` mit `record`. Dieses
Feld hat das Schema der passenden Runde oder Korrektur ohne
`sequence`. Nur bestätigte `kind:"events"`-Frames ändern den Ereigniscursor.
Vorläufige Meldungen werden nur solange gesendet, wie der kleine RAM-Puffer
sie vorhält. Beim Wiederverbinden werden bestätigte Messungen über den
bestehenden Cursor und gegebenenfalls das Journal nachgeholt.

### Abfrage und gespeicherte Messdaten

| `operation` | `arguments` | Ergebnis |
| --- | --- | --- |
| `director` | `{}` | Konfiguration/Revision, Renninstanz, Bereitschaft, Reservierung, Vormerkung |
| `snapshot` | `{}` | Lauf, Fahrer/Ergebnisse, Ampel, Strecke, Positionen, Cursor, Clientkurzprofile |
| `clock` | `{}` | Monotone Geräteuhr und Bootkennung |
| `events` | `{bootId,cursor,limit,positionRevision?}` | Neue dauerhafte/Live-Meldungen und geänderte Positionen |
| `history` | `{bootId,after,limit}` | Dauerhafte Meldungen nach Sequenz |
| `recover` | `{sessionId,after,limit}` | Dauerhafte Meldungen eines gespeicherten Messlaufs |
| `clients` | `{}` | Alle Carrera-Clientkurzprofile |
| `clients` | `{bootId,clientId,revision,section,offset,limit}` | Empfangene Clientdaten als Detailseite |

`after`, `revision`, `offset`, `limit`, Detail-`clientId` und `positionRevision`
als kanonische dezimale Strings senden. Ausnahme: `events.limit` ist eine Zahl
von 1 bis 32. `cursor` ist ein undurchsichtiger Wert wie `"19:8"`; mit dem Wert
aus dem Snapshot beginnen und nur bestätigte Folgewert übernehmen.

Ein Eintrag in `events.events` enthält `source:"durable"|"live"`, `record`
und bei Live-Meldungen `sequence`. Dauerhafte Messungen mit `record.id`
deduplizieren, Live-Meldungen mit Bootkennung und Live-Sequenz. `positions` ist
ersetzbarer aktueller Zustand, kein Messarchiv. `positionRevision` zurücksenden;
nur bei gelieferter Liste Positionen ersetzen. Die äußere Anschlussversion ist
2; eingebettete Records behalten ihre vorhandenen Schemata und können innen
`version:1` tragen. Das öffnet keinen alten Anschluss.

Bei `boot_changed` einen neuen Snapshot verwenden. Bei `live_cursor_expired`
Live-Zustand aus Snapshot ersetzen, dauerhafte Messungen aus `history` oder
`recover` nachholen und deduplizieren. Eine Lücke in Live-Positionen nicht als
vollständig rekonstruierte Geschichte darstellen. Nicht mehr lokal gespeicherte
Läufe kann das Gerät nicht nachliefern; Abschlussberichte sind ein getrennter
Exportweg. Datenlücken sichtbar halten, niemals Nullzeiten erfinden.

`clients` liefert `clientId`, stabile `driverId`, `connected`, `appVersion`
oder `null`, `profileRevision` und `lapRevision`. Detail-`section` ist `profile`,
`versions`, `vehicles` oder `laps`. Für `laps` die `lapRevision` senden, sonst
`profileRevision`. Bei `client_data_changed` Kurzprofil neu laden und Seiten
von vorn lesen. Antworten enthalten `offset`, `total`, `nextOffset`, `more`.
Für `profile` ist nur Offset 0 zulässig. Höchstens 8 Einträge pro Detailseite.

## Signierte Abschlussergebnisse ab 0.2.96

`GET /timing/v2/info` meldet `signed-results-v1`. Bei `type:"session"` und
`state:"finished"` enthält das Ergebnisfeld `resultProof` ein kompaktes JWS.
Der Nachweis wird beim journalisierten Laufabschluss einmal erstellt und
über den Live-Kanal, `events`, `history` und `recover` mit derselben
Ergebnisfassung ausgeliefert. Jede spätere Korrektur hat dieselbe Laufkennung
und eine höhere Sequenz mit eigener Signatur. Verwende die höchste gültig
signierte Sequenz für einen Lauf.

Das Browsermodul prüft neue Ergebnisse in `subscribe()` und `followEvents()`
automatisch. Bei direkter Abfrage lässt sich das Ergebnis vor dem Speichern
mit `await host.verifyResult(record)` prüfen. Ergebnisse aus Firmware vor
0.2.96 können ohne `resultProof` im Archiv stehen.

Für einen späteren Nachweis die vollständige Ergebnismeldung und den beim
Verbinden bestätigten öffentlichen Schlüssel speichern. Der Client stellt
ihn in `host.deviceIdentity.publicKey` bereit. Schlüsselfingerabdruck und
Gerätekennung ordnet die Zeitnahme dem bereits bestätigten Gerät zu. Das
aus `chost-client.mjs` importierbare `verifyResult(record, publicKey, {deviceId})`
prüft mit diesem vertrauenswürdigen Schlüssel auch ohne laufende ESP-Verbindung.

### Signaturformat

- JWS-Kopf mit `alg:"ES256"`, `typ:"chost-result+jws"` und `kid` als
  JWK-Fingerabdruck des ESP. Der eigene P-256-Geräteschlüssel signiert es.
- Die signierten Felder sind `version:1`, `deviceId`, `bootId`, `sessionId`,
  `id`, `sequence`, `clockMs` und `sha256`. Die beiden Zähler sind kanonische
  Dezimalstrings. `sha256` ist ungepolstertes Base64url über 32 Byte.
- SHA-256 wird über kompaktes UTF-8-JSON ohne Leerzeichen zwischen Werten und
  ohne Zeilenende gebildet. Erzeuge ein Array aus den folgenden Zeilen in der
  Reihenfolge von `results`. Stringwerte und Ganzzahlen unverändert übernehmen,
  `bestMs:null` bleibt `null`. Der Nachweis deckt die vollständige
  Ergebnisliste ab. Einzelne Live-Runden- und Sektormeldungen bleiben Teil des
  verschlüsselten Messdatenkanals.

```js
const rows = record.results.map(({driver, position, laps, totalMs, bestMs, penaltyMs}) =>
  [[driver.id, driver.name, driver.mac, driver.vehicleName, driver.connected],
   position, laps, totalMs, bestMs, penaltyMs]);
const canonicalBytes = new TextEncoder().encode(JSON.stringify(rows));
```

Die Zeitnahme prüft vor der Übernahme die Signatur gegen den bestätigten
Geräteschlüssel, die Bindung an das Ergebnis und den Hash über die
Ergebnisliste. Das Betreiberzertifikat berechtigt weiterhin zum Zugriff auf
die Schnittstelle.

## Rennleitung

Zuerst `director` lesen, dann `acquire` verwenden. Jede Änderung bindet die
aktuelle `revision`; aktuelle Laufbefehle zusätzlich dessen `sessionId`.

```javascript
let state = await host.acquire();
state = await host.configure({race: {
  mode: 'race', format: 'laps', lapCount: 15,
  yellowMinimumMs: 1000, yellowMaximumMs: 3000
}}, state.revision);
if (state.lobbyOpen && state.canReady && !state.hostReady) {
  state = await host.ready(true, state.revision, state.sessionId);
}
```

| `control.arguments.action` | Zusätzliche Felder | Wirkung |
| --- | --- | --- |
| `acquire` | keine | Externe Rennleitung reservieren |
| `release` | keine | Eigene Reservierung freigeben, kein Rennabbruch |
| `configure` | `expectedRevision`, `configuration`, optional `defer:true` | Validierte Teiländerung, gegebenenfalls vormerken |
| `cancel-pending` | `expectedRevision` | Vormerkung löschen |
| `ready` | `expectedRevision`, `sessionId`, `ready` als Boolean | Virtuellen Host bereit/nicht bereit setzen |
| `yellow-flag` | `expectedRevision`, `sessionId`, `active` als Boolean, beim Aufheben optional `restartLights` | Gelbe Flagge setzen oder aufheben ab 0.2.139 |
| `finish` | `expectedRevision`, `sessionId` | Bestehenden Ergebnisablauf auslösen |
| `restart` | `expectedRevision`, `sessionId` | Lauf beenden und die Lobby mit ihren Einstellungen für eine Wiederholung offen lassen |

### Session wiederholen

Ab Firmware **0.2.171** meldet der C-Host `session-restart-v1` in
`GET /timing/v2/info`. Die externe Rennleitung benötigt `race.control`
und die Reservierung am eröffnenden Host. Zeige „Session wiederholen“
für den angezeigten Lauf an, wenn `canRestart` wahr ist. Übergib
beim Klick die zur Anzeige gehörende Revision und Laufkennung.

```javascript
// Beim Anzeigen die Werte des aktuellen Laufs festhalten.
const {revision, sessionId, canRestart} = await host.acquire();
repeatButton.disabled = !host.info.features.includes('session-restart-v1') || !canRestart;
repeatButton.onclick = async () => {
  repeatButton.disabled = true;
  try {
    const reply = await host.restartSession(revision, sessionId);
    console.log(reply.lobbyOpen, reply.endedSessionId);
  } catch (error) {
    showError(error);
  }
  // Anzeige und Tasten aus einer neuen Abfrage aktualisieren.
  await refreshDirector();
};
```

`repeatButton`, `showError` und `refreshDirector` stellt die Anwendung.
Bei ausstehender Antwort muss `refreshDirector()` zuerst die
[ursprüngliche Anfrage klären](#was-erneut-versuchen-tun-soll).
Der C5 beendet den Versuch wie der lokale Race Monitor. Er trennt
die Fahrer und lässt die Lobby mit den bestehenden Einstellungen
offen. Die Fahrer treten in der Carrera-App erneut bei. Vor dem
nächsten Start gelten die normalen Freigaberegeln. Ein zusätzlicher
Aufruf zum Schließen oder Öffnen der Lobby entfällt. Das Modul
stoppt beim Wiederholen einen laufenden automatischen Öffnungsversuch.

Die Bestätigung enthält `lobbyOpen` und `endedSessionId`. Letztere ist
die Laufkennung der Zeitnahme. Im Live-Ereignis `race-state` meldet
`data.reason` den Grund `session_restarted`. Das Laufprotokoll und der
NanoTimer-Export führen den Grund ebenfalls mit. Die Rundendaten und
das signierte Ergebnis des gestarteten Versuchs bleiben erhalten.
Der C5 archiviert und synchronisiert den Lauf wie gewohnt.

Bei einem bestätigten `503 busy` auf `restartSession()` bleibt der
bisherige Lauf aktiv. Prüfe vor einem erneuten Versuch, ob Lauf und
Konfiguration noch dieselben sind. Bei
`409 race_changed`, `409 race_not_running` oder
`409 configuration_changed` den Zustand neu lesen und den alten
Befehl nicht auf einen nachfolgenden Lauf übertragen. Verwende
`retryPending()` nur, wenn die Antwort ausgeblieben ist.

Konfigurationsänderungen erfordern eine leere untätige Lobby, keine aktive
MRC-Verbindung, keinen beigetretenen Internetraum und keinen Firmwarevorgang.
`director.canConfigure` ist maßgeblich. Mit `defer:true` wird die Teiländerung
für den nächsten Leerlauf gespeichert, auch über Neustarts. Bei zwischenzeitlich
geänderter Konfiguration meldet `pending.state` einen `conflict`; nichts wird
blind überschrieben. Bei Speicherfehlern bleibt die Vormerkung ausstehend.

`ready` ist während eines Rennens unzulässig. Im Training gelten weiter die
Trainingsregeln. Bereitschaft ersetzt keine echten Fahrer-/Ladevoraussetzungen.
`finish` benutzt den vorhandenen Ergebnisablauf und erzeugt keine erfundenen
Runden. Der raumerstellende Host bleibt bei gemeinsamem Fahren zuständig.

Audioeinstellungen gehören zur jeweiligen Browseransicht. Für eigene Ansagen
kann die Zeitnahme empfangene Runden-, Strafzeit- und Streckenereignisse
verwenden. Die Carrera-Lobby, WLAN, Hostkennwort, Discord-Zugänge, Gerätediagnose
und Firmwarewartung sind Aufgaben der lokalen Einrichtung.

### Hostnamen ab 0.2.137

Club- und Lobbyname sowie Konto- und Autoname des virtuellen Hosts werden
in der lokalen **Einrichtung** geändert. Die externe Zeitnahme kann sie über
`director.configuration` lesen. `snapshot.fakeHost` enthält die beiden
Namen des virtuellen Hosts. `GET /timing/v2/info` meldet
`host-names-read-only-v1`.

Enthält `configure` einen abweichenden Namen, wird die gesamte Anfrage mit
`403 host_names_read_only` abgelehnt. Das gilt auch beim Vormerken einer
Änderung. Eine zurückgesendete Konfiguration mit identischen Namen bleibt
gültig.

### Eigener Lobbyname für die externe Zeitnahme ab 0.2.138

Eine zertifizierte Rennleitung kann im Modus „Externe Zeitnahme“ mit
`host.configure({externalLobbyName: 'Clubrennen'}, revision)` einen eigenen
Lobbynamen speichern. Die Rennleitungssperre gilt. Der Host übernimmt den
Namen bei leerer Lobby. `defer: true` merkt die Änderung bis zu einer leeren
Lobby im Modus „Externe Zeitnahme“ vor.

`configuration.lobbyName` bleibt der in der lokalen Einrichtung gespeicherte
Name. `configuration.externalLobbyName` enthält den Namen der Zeitnahme.
`activeLobbyName` zeigt den aktiven Namen. Mit `externalLobbyName: ''` gilt
auch in der externen Zeitnahme der lokale Name. Im Standalone-Betrieb gilt
der lokale Name aus der Einrichtung. `/timing/v2/info` meldet
`external-lobby-name-v1`.

### Konfigurationsfelder

Teiländerungen sind erlaubt; unbekannte Felder, falsche Typen und ungültige
Werte werden abgelehnt. Zahlen sind JSON-Zahlen, Booleans nur `true`/`false`.

| Objekt | Felder und Grenzen |
| --- | --- |
| Wurzel | `clubName` und `lobbyName` sind ab 0.2.137 schreibgeschützt |
| Wurzel | `externalLobbyName`: 0 bis 61 UTF-8-Bytes ab 0.2.138 |
| `fakeHost` | `accountName` und `carName` sind ab 0.2.137 schreibgeschützt |
| `race` | `mode`: `training`/`race`/`individual`; `format`: `laps`/`time`; `lapCount`: 1..1000; `durationSeconds`: 60..59940, volle Minuten; `yellowMinimumMs`/`yellowMaximumMs`: 1000..30000, Minimum ≤ Maximum; `startLights`: Boolean; `yellowRestartLights`: Boolean ab 0.2.133, Standard `false` |
| `track` | `type`: `modules`/`free`; `name`: 1..61 UTF-8-Bytes; `minimumLapSeconds`: 0..3600; `targetsPerLap`: 1..32 bei freier Strecke (ab 0.2.76); `lapDistanceEnabled`: Boolean, Standard `false`; `lapDistanceTolerancePercent`: 1..99, Standard 15 (experimentell, ab 0.2.148); bei Modulen `code`, `sectorParts` |
| `driving` | `drive`: 0..1; `wear`: 0..5; `steering`: 0..2; `steeringAssist`: 0..4; `brakeAssist`: 0..3; `wall`: 0..3; `tireMultiplier`/`fuelMultiplier`: 0..100; `penalty`, `yellowHostOnly`, `boost`, `allowOwnDrivingSettings`: Boolean |

Ältere Zeitnahmen dürfen `startDelaySeconds` weiter mitsenden. Das Feld hat keine Wirkung. Der API-Status gibt dafür und für `startRemainingMs` den Wert 0 zurück.

Konfigurations-`sectorParts` sind eindeutige Teilpositionen **ab 1**, höchstens
16, ohne das Start-Ziel-Modul. Positionsmeldungen und `snapshot.sectorParts`
verwenden dagegen die bestehenden **nullbasierten** Indizes. Bei `type:"free"`
werden Code und Sektoren geleert; ausdrücklich nichtleere Modulfelder werden
abgelehnt. Streckenname und Mindestzeit bleiben aktiv. Modulcodes müssen dem
unterstützten Carrera-Streckenformat entsprechen.

Für freie Strecken ist `targetsPerLap: 1` der Standard. Ab 2 gruppiert der
Host die von der App bestätigten Intervalle pro Fahrer. Bestätigte
Host-Runden, Mindestzeitprüfung und Ergebnisse verwenden die gesamte Gruppe.
Für Rundenrennen muss `lapCount * targetsPerLap` höchstens 1000 sein;
andernfalls wird die Konfiguration mit `too_many_target_detections` abgelehnt.
Die Konfiguration eines Targets ändert die bisherige Ausgabe nicht.

Bei deaktivierten persönlichen Einstellungen gelten die Vorgaben des Hosts. [Fahrhilfen für Challenges](#fahrhilfen-für-challenges-ab-02188)

### Rennen ohne Hostfreigabe ab Firmware 0.2.70

`race.mode: "individual"` verwendet weiterhin das gewählte Runden- oder Zeitrennen.
Jeder Fahrer startet nach seinem eigenen „Fertig“ und nach der Verbindung der
App mit seinem Fahrzeug. Der C-Host gibt den Start ab Firmware 0.2.133 erst
nach dieser Fahrzeugbestätigung gezielt für den jeweiligen Fahrer frei.
Der Modus verwendet keine Hostfreigabe und keine Startampel. Die App beendet
ihr eigenes Rennen und erhält ausschließlich ihr
eigenes Ergebnis; andere Fahrer bleiben im Fahrbetrieb. Neue Fahrer können
auch währenddessen beitreten. `startLights` wird in diesem Modus auf `false`
normalisiert; Gelbzeiten werden nicht angewendet.

`director.individualStart` und `snapshot.individualStart` zeigen diesen Modus an.
`driver-started` und `driver-finished` melden den Beginn und Abschluss je
`clientId`; `completed:false` bedeutet einen abgebrochenen Teilnehmer, keine
Zielankunft. Rundenzeit und Rundenlimit werden weiterhin aus echten Appdaten
gebildet. Ein `driver-finished` beendet nicht die Rennen der anderen Fahrer.
`finish` durch die Rennleitung beendet alle gerade aktiven Teilnehmer jeweils
mit eigenem Ergebnis. `canReady` bleibt dabei `false`.

Parallel laufende Einzelrennen gehören zu einer gemeinsamen Hostaufzeichnung.
Sie wird abgeschlossen und an Discord übergeben, sobald kein Teilnehmer dieser
Gruppe mehr aktiv ist. Einzelresultate werden davor gesichert. Eine neue Gruppe
bekommt eine neue Laufkennung; Historie und Ergebnisse abgeschlossener Fahrer
bleiben erhalten, auch nachdem deren Verbindung freigegeben wurde.
Der bisherige NanoTimer-Sammelabschluss bleibt auf sechzehn Ergebniszeilen
begrenzt und zeigt je Fahreridentität den zuletzt beendeten Versuch. Die
vollständigen einzelnen Versuche bleiben in den Liveereignissen und im
Laufarchiv erhalten.

### Adresse über Bluetooth abfragen

Ab 0.2.94 in allen drei Betriebsmodi verfügbar. Die Anwendung verbindet sich
mit dem konfigurierten Bluetooth-Namen des CHOST, aktiviert Benachrichtigungen
auf der TX-Eigenschaft und schreibt `CMD_GET_CONFIG` auf RX. Die Antwort endet
mit LF und kann auf mehrere Benachrichtigungen verteilt sein.

```text
MSG_CONFIG:{"ipAddress":"192.168.1.120","hostname":"chost-beispiel.local"}
```

Die Antwort enthält genau diese beiden Felder. Ohne WLAN-Verbindung steht in
`ipAddress` der Wert `null`. Der konfigurierte Hostname wird weiterhin
ausgegeben. Geräte mit knappem Arbeitsspeicher können Bluetooth während einer
Systemübertragung oder des Internetverbunds vorübergehend pausieren.

| Bluetooth | UUID |
| --- | --- |
| Dienst | `6e400001-b5a3-f393-e0a9-e50e24dcca9e` |
| RX, Befehl schreiben | `6e400002-b5a3-f393-e0a9-e50e24dcca9e` |
| TX, Benachrichtigung abonnieren | `6e400003-b5a3-f393-e0a9-e50e24dcca9e` |

## ESP-Betriebsmodus

Ab 0.2.93 meldet `GET /timing/v2/info` das Merkmal `operating-mode-control-v1`.
Das öffentliche Feld `operatingMode` verwendet `standalone`,
`mrc` (Bluetooth-Zeitschleife) oder `external` (Externe Zeitnahme).
`operatingModeControlAvailable` zeigt die Verfügbarkeit der Funktion an.

Im Browsermodul die zertifizierte Verbindung mit `timing.read` und
`race.control` aufbauen. Das Modul unterstützt diese Anmeldung in allen drei
Betriebsmodi. Im Standalone-Modus und bei der Bluetooth-Zeitschleife kann die
Anwendung über diese Anmeldung den ESP-Betriebsmodus lesen und umstellen.
Rennsteuerung und der Zeitnahmefeed stehen im Modus `external` zur Verfügung.

| Browsermodul | Verschlüsselte Operation `operating-mode` |
| --- | --- |
| `operatingMode()` | `{"action":"status"}` |
| `setOperatingMode("external")` | `{"action":"set","mode":"external"}` |

Beide Befehle erfordern `race.control`. Die Antwort meldet `mode`, `label`,
`changing`, `canChange` und gegebenenfalls `blockReason`. Der ESP startet bei
einem tatsächlichen Wechsel neu. Nach einer Bestätigung mit `changing: true`
erneut `info` abfragen, bis ein neuer `bootId` und der gewünschte
`operatingMode` bestätigt sind. Danach eine neue zertifizierte Sitzung
öffnen. Der Aufruf mit dem bereits aktiven Modus erfordert keinen Neustart.

Der Wechsel benötigt eine freie Lobby und einen getrennten Internetverbund.
`mode_change_blocked` gibt eine aktuelle Sperre an. `transfer_busy` zeigt eine
Hintergrundübertragung an. `director_busy` zeigt, dass ein anderer
Controller die Rennleitungssperre hält. Das Rennformat wird unabhängig davon
weiterhin über `configure({race: ...}, revision)` eingestellt.

## Lokale Carrera-Lobby ab 0.2.129

Am eröffnenden C-Host im Modus **Externe Zeitnahme** meldet die
Informationsabfrage das Merkmal `lobby-control-v1`. Eine zertifizierte
Sitzung mit `race.control` kann die lokale Carrera-Lobby abfragen, öffnen
und schließen.

| Browsermodul | Verschlüsseltes `operation: "lobby"` |
| --- | --- |
| `lobbyStatus()` | `{"action":"status"}` |
| `openLobby()` | `{"action":"open"}` |
| `closeLobby()` | `{"action":"close"}` |

Die Antwort enthält `open`, `hostReady` und ab 0.2.171 `busy`.
Öffnen und Schließen belegen
die Rennleitungssperre. Schließen trennt die Fahrer und schließt einen
aktiven Lauf ab. Seit **0.2.149** bleibt der Internetraum bestehen.
Die Host-Verbindung wird separat über die Raumaktion zum Verlassen beendet.
Bis einschließlich 0.2.148 trennt der Lobbybefehl auch den Internetverbund.
Für die Startfreigabe im manuellen Rennmodus bleibt
`ready(true, revision, sessionId)` zuständig.

### Automatisch öffnen, sobald der C-Host wieder bereit ist

Für automatisches Warten genügt auf der bestehenden Verbindung mit
`race.control` dieser Aufruf aus dem [aktuellen Browsermodul](chost-client.mjs).

```js
await host.openLobbyWhenReady();
```

`openLobby()` meldet ein bestätigtes `503 busy` als `ChostError`.
`openLobbyWhenReady()` wartet in diesem Fall und versucht das Öffnen
erneut. Verwende pro Klick genau eine der folgenden Varianten oder den
einfachen Aufruf oben.

#### Optional einen Wartehinweis anzeigen

Mit `onBusy` erfährt die Oberfläche einmalig, dass der C-Host noch
beschäftigt ist. Hier sind `openButton` und `statusElement` die Taste
und das Textfeld der Zeitnahme. `refreshLobby()` aktualisiert die
Tasten anhand des bestätigten Lobbyzustands.

```js
openButton.disabled = true;
try {
  await host.openLobbyWhenReady({
    onBusy() {
      statusElement.textContent = 'C-Host speichert noch. Lobby öffnet automatisch …';
    }
  });
} finally {
  statusElement.textContent = '';
  await refreshLobby();
}
```

#### Optional Warten abbrechen

**Nur wenn der Nutzer das Warten selbst beenden können soll**, braucht
die Zeitnahme eine Abbruchtaste. `stop` ist ein frei gewählter Name
für einen `AbortController` im Browser. Ein Klick auf „Warten abbrechen“
ruft `stop.abort()` auf und verhindert weitere Öffnungsversuche.

Die Verbindung und ein laufendes Rennen bleiben bestehen. Die Taste
schließt keine Lobby. Ein bereits gesendeter Öffnungsbefehl kann noch
erfolgreich sein. Prüfe deshalb anschließend den tatsächlichen Lobbyzustand.

```js
const stop = new AbortController();
cancelButton.onclick = () => stop.abort();
cancelButton.hidden = false;
openButton.disabled = true;
try {
  await host.openLobbyWhenReady({signal: stop.signal});
} catch (error) {
  if (error.name !== 'AbortError') throw error;
} finally {
  cancelButton.hidden = true;
  cancelButton.onclick = null;
  await refreshLobby();
}
```

Erzeuge `stop` bei jedem neuen Öffnungsvorgang neu. Verwende für den
Live-Stream einen eigenen Controller, damit der Abbruch nur das Warten
auf die Lobby betrifft.

#### Fehler und Wartezeiten

`refreshLobby()` gehört zur Zeitnahme. Kläre eine noch ausstehende
Antwort zuerst mit `retryPending()`. Lies danach `await host.lobbyStatus()`
und aktualisiere die Tasten wie [oben beschrieben](#busy-in-der-eigenen-oberfläche-anzeigen).
Ein bestätigtes `503 busy` steht in der entschlüsselten Antwort. Allein der
äußere HTTP-Status genügt für diese Prüfung nicht. Ältere Firmware kann
das Feld `busy` in der Statusabfrage weglassen.

Der erste Aufruf bestimmt für gleichzeitige Aufrufer die Wartezeit,
den Abbruch und den einmaligen Hinweis. Nach bestätigtem `503 busy`
folgt eine neue Anfrage nach 250, dann 500 und danach jeweils 1.000
Millisekunden. `timeoutMs` begrenzt das Zeitfenster für weitere Versuche
auf standardmäßig 45.000 Millisekunden. Zulässig sind 0 bis 120.000.
Eine bereits gesendete Anfrage kann später antworten. Beim Ablauf
erhält die Anwendung den letzten Fehler. Schließen, Freigeben der
Rennleitung, Wiederholen der Session und erneutes Verbinden stoppen
weitere Öffnungsversuche.

Ein bestätigtes `busy` verbraucht eine Sequenznummer. `retryPending()`
dient nur der Klärung einer ausstehenden Antwort. `director_busy`,
`lobby_busy` und fehlende Rechte gehen direkt an die Anwendung zurück.
Die Funktion erteilt keine Startfreigabe. Vor `ready(true, …)` den
aktuellen Rennzustand, die Revision und die Sitzungskennung prüfen.

### Nach Rennende die Lobby wieder öffnen

**„Auf Fahrer warten“ setzt eine bestätigte offene Lobby voraus.** Der
C-Host speichert den Zustand auch über einen Neustart hinweg. Eine
Verbindung mit `timing.read` liefert Messdaten. Für `lobbyStatus()` und
das Öffnen braucht der Client zusätzlich `race.control`.

Für eine Wiederholung mit `session-restart-v1` und `canRestart=true`
nutze [`restartSession()`](#session-wiederholen). Bestätigt die Antwort
`lobbyOpen=true`, können die Fahrer wieder beitreten. Bei
`canRestart=false` lies den Zustand neu. Schließe eine offene Lobby
nicht vorsorglich, denn `closeLobby()` trennt alle Fahrer.

Angenommen, `closeLobby()` war erfolgreich und danach meldet `snapshot()`
ein bestätigtes `503 busy`. Dann kam `openLobbyWhenReady()` noch gar
nicht zum Einsatz. Die Lobby bleibt geschlossen, auch wenn die Zeitnahme
wieder Daten empfängt. Zeige „Lobby geschlossen – erneut versuchen“.

#### Was „Erneut versuchen“ tun soll

1. **Ausstehende Antwort klären.** Verwende denselben Client. Ist
   `host.pending` gesetzt, kläre die Anfrage zuerst mit
   `await host.retryPending()`. Solange die Antwort aussteht, zeige
   „Lobbyzustand unbekannt“ und sende keinen neuen Befehl. Ein HTTP-Fehler
   oder `busy` auf der Gerätewebseite sagt nichts über den Erfolg des
   Lobbybefehls aus. Bei einem bestätigten `503 busy` in der
   entschlüsselten Antwort ist die Anfrage bereits abgeschlossen.
   Verwende dafür kein `retryPending()`.
2. **Auftrag prüfen.** Lies `await host.lobbyStatus()` und
   `await host.state()`. Vergleiche Gerät, `bootId`, `sessionId` der
   Rennleitung und `revision` mit dem erwarteten Stand. Bei einem Wechsel,
   einer anderen Rennleitung oder unklarer Zuordnung zeige den aktuellen
   Stand und fordere eine neue Entscheidung an. Eine absichtlich
   geschlossene Lobby bleibt zu.
3. **Beim fehlgeschlagenen Schritt fortsetzen.** Wiederhole eine noch
   benötigte Abfrage wie `snapshot()`. Prüfe vor dem Konfigurieren
   `canConfigure`. Scheitert eine benötigte Abfrage erneut, zeige den
   Fehler an und halte den Vorgang an. Ist die Lobby offen, überspringe das
   Öffnen. Ist sie geschlossen und gilt der Auftrag zum Öffnen noch,
   rufe `await host.openLobbyWhenReady()` auf. Nur dieser Aufruf
   wiederholt das Öffnen bei bestätigtem `503 busy` automatisch.
4. **Öffnung bestätigen.** Erst bei `open=true` in der Lobbyantwort
   oder `lobbyOpen=true` im aktuellen Rennzustand können Fahrer beitreten.
   Nach Abbruch oder Zeitablauf kläre ausstehende Antworten und lies den
   Zustand erneut. Bleibt die Lobby zu, biete „Erneut versuchen“ an.

**Die manuelle Startfreigabe ist ein eigener Schritt.** Lies bei
reservierter Rennleitung unmittelbar davor `const state = await host.state()`.
Sende `await host.ready(true, state.revision, state.sessionId)` nur für
den gewählten Lauf und nur bei
`state.lobbyOpen && state.canReady && !state.hostReady`.
Bei `canReady=false` bleibt die Freigabe auch nach Ablauf der Wartezeit
gesperrt. Wiederhole keinen alten Startbefehl.

## Fahrzeugabfrage nach Carrera-Benutzer-ID ab 0.2.130

Eine zertifizierte Sitzung mit `timing.read` kann im Modus **Externe
Zeitnahme** den gemeldeten Fahrzeugbestand eines verbundenen Carrera-
Benutzers abfragen. Der eröffnende C-Host liefert die Daten aus der Handy-
Verbindung. Das Handy meldet die Liste beim Beitritt. Eine Abfrage per UUID
ohne verbundenes Handy liefert `player_not_connected`. Wenn die App ihre
Liste noch nicht gemeldet hat, meldet der Host `vehicle_catalog_pending`.

Der C-Host legt für die Fahrzeugabfrage keine Benutzerliste und keinen
Fahrzeugbestand im Dateisystem ab. Beim Upgrade werden die vom lokalen
Import in 0.2.129 erzeugten Dateien entfernt. Die externe Zeitnahme
verwaltet ihre Zuordnungen und entscheidet über ihre eigene Speicherung.

In `GET /timing/v2/info` steht `vehicle-catalog-v1`. Aufruf im
Browsermodul: `await host.vehicleCatalog(playerId)`. Auf dem verschlüsselten
Kanal lautet der Aufruf `operation: "vehicle-catalog"` mit `{"playerId":"…"}`.
Der Host akzeptiert die UUID mit oder ohne Bindestriche. Die erste Seite
enthält bis zu acht Fahrzeuge in `vehicles`, dazu `playerId`, `revision`,
`offset`, `total`, `nextOffset` und `more`. Weitere Seiten werden mit
`await host.vehicleCatalog(playerId, {offset: page.nextOffset, revision: page.revision})`
angefordert. Bei einer zwischenzeitlichen Änderung antwortet der Host mit
`vehicle_catalog_changed`. Die Abfrage beginnt dann wieder bei der ersten Seite.

Ein Fahrzeug enthält `vehicleInstanceId`, `vehicleId`, `address`,
`modelName`, `nickname` und `calibrationVersion`. `vehicleId` bezeichnet
die Carrera-Modellkennung. `vehicleInstanceId` unterscheidet einzelne Autos
auch bei baugleichen Modellen und aktiven Manufacturer Tags. Diese Kennung
bleibt für denselben Betreiber, dieselbe Benutzer-ID, dasselbe Auto und
denselben C-Host stabil. Bei aktivierten Manufacturer Tags enthält `address`
weiterhin den herstellerbezogenen Tag. Einträge mit fremder Besitzer-ID
oder fehlender Bluetooth-Adresse werden übersprungen.

## Gemeinsam fahren

Firmware ab 0.2.92 meldet in `GET /timing/v2/info` das Merkmal
`room-control-v1`. `roomControlAvailable` zeigt an, ob der Betriebsmodus und
die Betreiberfreigabe auf diesem ESP32 die Raumschnittstelle grundsätzlich
erlauben. Für alle Raumaktionen benötigt die verschlüsselte Sitzung
`race.control`. Beim beigetretenen Host kann `available` für den Zeitnahmefeed
false und `roomControlAvailable` gleichzeitig true sein. Mit `race.control`
kann sich die Anwendung dort jederzeit für die Raumsteuerung neu anmelden.
Renndaten und Rennsteuerung liegen beim eröffnenden Host.

| Aufruf im Browsermodul | Verschlüsseltes `operation: "room"` | Wirkung |
| --- | --- | --- |
| `roomStatus()` | `{"action":"status"}` | Aktueller Stand |
| `createRoom()` | `{"action":"create"}` | Richtet einen Raum ein |
| `joinRoom(invitation)` | `{"action":"join","invitation":"<vollständige Einladung>"}` | Tritt dem Raum auf diesem Host bei |
| `leaveRoom()` | `{"action":"leave"}` | Trennt den Verbund auf diesem Host |

Erstellen, Beitreten und Verlassen belegen die vorhandene Rennleitungssperre
für diese Sitzung. Bei einem anderen aktiven Controller kommt `director_busy`.
Weitere Aufrufe der Sitzung halten ihre Sperre wie bei anderen
Rennleitungsbefehlen aktiv. Bei Funkunterbrechungen verwendet das Modul
`retryPending()` für dieselbe Anfrage. Erstellen und Beitreten setzen eine
offene lokale Carrera-Lobby voraus. Für Änderungen muss die Sitzung auf dem
ESP32 frei sein.

Ein erfolgreicher Aufruf liefert `room` und `directorOwned`. `room.active` zeigt
den örtlichen Verbund, `room.leader` die eigene Rolle. Polling mit
`roomStatus()` etwa einmal pro Sekunde bis zur vollständigen Verbindung.
`room.registered` bestätigt die Anmeldung beim Vermittlungsserver.
`room.ready`, `room.directEncrypted` und `room.directPeers > 0` bestätigen die
direkt verschlüsselte Verbindung zum anderen ESP32. `room.lobbyOpen` und
`room.busy` zeigen die lokale Carrera-Lobby an.

Der eröffnende Host liefert dem Inhaber der Rennleitungssperre
`room.invitation`, sobald die Anmeldung abgeschlossen ist. Die vollständige
Einladung auf dem **zweiten** ESP32 an `joinRoom()` übergeben. Die Einladung
enthält Zugangsdaten und gehört weder in Logs noch in eine öffentliche URL.
Ein lokaler RaceCode genügt beim Internetverbund nicht.

Fehler sind unter anderem `lobby_busy`, `lobby_closed`, `room_active`,
`invalid_invitation`, `transfer_busy` und `control_not_permitted`. Scheitert der
asynchrone Aufbau, zeigt der Status wieder `active: false` mit dem Grund in
`room.message`. Gibt es auf dem beigetretenen Gerät keine lokale
Carrera-Sitzung, ist `leaveRoom()` dort auch nach einer erneuten Anmeldung
verfügbar.

### NanoTimer-Lobby und Standalone

NanoTimer lädt die öffentliche Raumliste separat aus seinem eigenen
Verzeichnis. Das Öffnen der Lobbyansicht ändert den Raumzustand nicht. Bei
einer verbundenen Sitzung mit Raumsteuerung fragt NanoTimer zuerst
`roomStatus()` ab. Beim Hosten oder Beitreten öffnet NanoTimer bei Bedarf
zuerst die lokale Carrera-Lobby mit `openLobby()`. Zum Verlassen des
Internetraums verwendet es `leaveRoom()`.

Im Standalone-Modus liefert `GET /timing/v2/info` HTTP 200 mit
`roomControlAvailable: false` und `error: "mode_inactive"`. NanoTimer
überspringt dann `roomStatus()`. Ein gesendeter Raum-RPC einer zertifizierten
Controllersitzung liefert denselben Fehler mit `status: 409` innerhalb der
verschlüsselten Antwort. Der äußere HTTP-Status ist 200. Die aktuelle
zertifizierte Raumschnittstelle setzt **Externe Zeitnahme** voraus.
`room/status` liefert den Verbindungszustand und den Status der lokalen Lobby.
Lobbyname, Strecke, Rennformat und Setup sind keine Felder dieser Antwort.

Seit **0.2.159** verarbeitet ein beitretender Host Einstellungen und
Lobbyübersichten getrennt nach ihrem jeweiligen Aktualitätsstand. Zustände
nach `createRoom()` und `joinRoom()` weiterhin über `roomStatus()` verfolgen.
Die Einladung steht dem berechtigten Controller nach der Registrierung bereit.

## Ampel und Uhr

Die Carrera-App zeichnet ihre Ampel selbst. Der Host kündigt den Zeitplan an
und verwendet seinen vorhandenen Startablauf. Die Zufallszeit zwischen Gelb
und Grün wird einmal pro Start gewählt und veröffentlicht.

Training (Carrera-Renntyp `Free`) verwendet keine Startampel. Nach dem Laden
der Rennszene gibt der Host den Fahrbetrieb direkt frei, auch wenn die
Ampelvorgabe für Rennen eingeschaltet bleibt. Carrera sendet im Training
keine Startbereitschaft; darauf darf die Zeitnahme nicht warten. Für diesen
Ablauf entstehen kein Ampelplan und keine Ampelphasen. Die Bestätigung einer
Autoverbindung ist davon unabhängig. Runden- und Zeitrennen mit `mode:"race"` behalten den
Bereitschafts- und Ampelablauf. Der Modus `individual` verwendet keine Ampel.

`snapshot.startPlan` bzw. `start-plan.data` enthält `announcedClockMs`,
`yellowDurationMs`, `visibleUntilClockMs`, `phase` und `phases:[{phase,clockMs}]`.
Phasen: `red-1`, `red-2`, `yellow`, `green`. `start-phase.data.scheduledClockMs`
nennt den geplanten Beginn, `start-cancelled` verwirft den Plan. Die Zeitnahme
plant mit diesen Zeitstempeln, nicht mit dem zufälligen Ankunftsmoment einer
Abrufantwort. Keine hardwaregenaue Bildschirmsynchronisation behaupten.

`clockMs` ist die monotone Millisekundenuhr dieses Gerätestarts als String.
Mehrere Uhrabrufe und die halbe Hin-/Rücklaufzeit für eine relative Abbildung
verwenden; kurze Laufzeiten bevorzugen. UTC ist nicht die Messbasis. Bestätigte
`durationMs`, `penaltyMs`, `totalMs` sind Ganzzahlen in Millisekunden.

## Messungen und Clientdaten


### Fahrerprofil

```json
{"id":"55555555555545558555555555555555","name":"Fahrer A","mac":"001122334455","vehicleName":"Auto A","connected":true}
```

`id` ist die stabile Fahrerkennung innerhalb der Daten. Name bis 80 und
Fahrzeugname bis 160 Unicode-Zeichen; vor Auswahl können Namen/MAC leer sein.
Die MAC ist eine Zeichenfolge, niemals eine Zahl. Führende Nullen erhalten.
`connected` beschreibt die Handyverbindung und bestätigt keine Funkverbindung
zum Auto. `clientId` der Live-Meldungen ist dagegen eine lokale kurzlebige
Ganzzahl; über `driver-state`/`snapshot.driverStates` zur Fahrerkennung zuordnen.
Nicht allein mit Namen, Fahrzeugnamen oder einem alten `clientId` buchen.

### Dauerhafte Records

Jeder Record besitzt `id`, `sequence`, `sessionId`, `clockMs`, `type`.
In `history`/`recover` steht er direkt im Array `events`, im v2-Abruf unter `record`.

| Typ | Weitere Felder und Regel |
| --- | --- |
| `driver` | `driver`: Profil vollständig aktualisieren; `connected:false` ist Trennung, kein Löschen seiner Runden |
| `crossing` mit `lap:0` | `driver`, `durationMs:null`, `penaltyMs:0`; erste Messreferenz, keine abgeschlossene Runde |
| `crossing` mit `lap>=1` | `driver`, `lap` (bis 100000 im Nachrichtenschema), `durationMs`, `penaltyMs`; bestätigte Runde. Rundenzeit 1..86400000 ms, Strafe 0..86400000 ms. Der aktuelle Host hält höchstens 1024 Rundensätze je Fahrer |
| `lap-correction` | `driver`, `measurementId`, `durationMs`, `penaltyMs`; vorhandene Messung mit dieser Kennung ersetzen. Enthält kein neues `lap`-Feld und erhöht nicht die Rundenzahl |
| `session`, `state:"running"` | Beginn des laufenden Laufs |
| `session`, `state:"finished"` | `results`: vollständige Ergebnisliste, höchstens 16 Zeilen; kann bei später Korrektur erneut kommen und ersetzt den bisherigen Ergebnisstand |

Eine Ergebniszeile hat `driver`, `position` (ab 1), `laps`, `totalMs`,
`bestMs` (Zahl oder `null`) und `penaltyMs`. `totalMs` summiert die Rundenzeiten
**ohne** zusätzliches Addieren der separat angegebenen Strafsumme. Fehlerhaft
kurze Runden sind bereits durch die Host-Mindestzeitprüfung behandelt.
Die rohen App-Rundenzähler aus Positionen nicht zusätzlich zählen.

### Ergänzende Live-Typen

| Typ | Felder unter `data` |
| --- | --- |
| `driver-state` | `driver` (Profil), `clientId`, `ready`, `readyToStart`, `readyToEnd` |
| `driver-started` | `clientId`, `individualStart:true`: dieser Fahrer startet unabhängig |
| `driver-finished` | `clientId`, `individualStart:true`, `completed`: eigenes Ergebnis bereit oder nach Verbindungsabbruch beendet; andere bleiben aktiv |
| `driver-removed` | `clientId`, `connected:false`; lokale Zuordnung entfernen, historische Messungen behalten |
| `position` | `clientId`, `trackPosition` (nullbasierter Modulindex), `offTrack`, `trackValid`, `finishedLap`, `currentLap`, optional `moduleCode`, `observedClockMs` (Zeichenfolge), `clockSource:"host_receive_monotonic_ms"` |
| `race-state` | `state`: `loading`, `running`, `ending`, `finished` oder `idle`; optional `reason`, `startLights`, `phoneVehicleConnectionConfirmed` |
| `host-ready` | `ready`: Freigabe der Rennleitung |
| `configuration` | Die beschriebenen Einstellungen plus Rennformat/Streckenname |
| `sector-crossing` | `clientId`, `reader`, `milliseconds` (Ganzzahl der monotonen Hostuhr). Messpunkt 0 ist Start-Ziel, weitere von 1 bis höchstens 16 |
| `sector-lap` | `clientId`, `measurementLap`, `milliseconds` (Dauer), `sectors` als Liste `{number,valid,milliseconds?}`; bei ungültigem Sektor fehlt seine Zeit. Bei freier Strecke mit mehreren Targets kennzeichnet `source: "app_confirmed_target_intervals"` die Sektoren aus App-Zeiten (ab 0.2.77) |
| `track-gap` | `lap`, `resolved`, `parts` (Teilnummern **ab 1**), `driver` mit `clientId`, Namen und `tag`; `trackCode` ordnet die Teilnummern dem Streckenplan zu. Die inneren Felder `id` und `sessionId` dienen der Anzeige. Die äußeren Kennungen identifizieren Ereignis und Lauf. |
| `track-tone` | Ab 0.2.135. Ein Browser hat den zu `track-gap` gehörenden Streckenton gestartet. Dieselben Teilnummern, Fahrer, Runde und inneren Warnungskennungen. `receivedUptimeMs` ist die Empfangszeit der ursprünglichen Warnung am Host. Mehrere Wiedergaben derselben Warnung ergeben einen Eintrag. |
| `penalty` | `clientId`, `lapNumber` (rohe App-Rundennummer), `penaltySeconds` (erkannte Erhöhung), `totalPenaltySeconds` (absoluter Strafstand dieser App-Runde) |
| `yellow-flag` | `active`: Gelb ist aktiv. `restarting` ist ab 0.2.133 während der optionalen Neustartampel wahr. `active` bleibt bis Grün wahr. Die Rennuhr läuft durch. |
| `start-plan`, `start-phase`, `start-cancelled` | Siehe Ampel und Uhr |

`penalty` ist eine unmittelbare Hinweismeldung. Für die Rundenbuchhaltung
gelten die absoluten `penaltyMs` der bestätigten Runde/Korrektur; nicht beide
Strafmeldungen addieren. Strafsenkungen können über `lap-correction` kommen.
Bei `track-gap.resolved:true` wurde ein Teil nachgemeldet; eine Anzeige
berichtigen statt erneut bestrafen. Positions-/Sektormeldungen basieren auf
empfangenen Appdaten, nicht auf einer zusätzlichen präzisen Fahrzeugortung.
Eine fehlende, ungültige oder verspätete Meldung nicht durch eine erfundene
Sektorzeit ersetzen. Die Modulindexbasis und Teilnummernbasis unterscheiden sich.
Bei `app_confirmed_target_intervals` ist jeder Sektor das von der App
gemeldete Intervall zwischen zwei Erkennungen. Der Host meldet die Sektoren
mit der gültigen gruppierten Runde. Die Dauer enthält keine Zeitstrafe.
Gesamtzeit und Teilzeiten werden jeweils auf ganze Millisekunden gerundet.


## Empfangene Clientdaten

### Inhalt von `profile`

| Feld | Herkunft und Bedeutung |
| --- | --- |
| `playerId`, `reportedPlayerName` | Anmeldung der Carrera-App; ursprünglicher Name kann leer sein |
| `name`, `experience` | Verwendeter Fahrername und gemeldeter Erfahrungsstand |
| `reportedFields` | Namen der Zustandsfelder, die in dieser Carrera-Verbindung tatsächlich empfangen wurden; nicht aufgeführte skalare Zustandswerte sind nur bisherige beziehungsweise anfängliche Hostzustände |
| `configurationHash` | Empfangener 64-Bit-Konfigurationswert als genau 16 kleine Hexzeichen |
| `networkAddress`, `networkPort` | Vom Host beobachteter Verbindungsendpunkt; keine Geräteidentität und kein Nachweis einer direkten Handyadresse bei Hostverbund |
| `messageVersionCount` | Anzahl der ursprünglich empfangenen Versionsplätze einschließlich leerer Plätze |
| `vehicleCatalogReceived`, `vehicleCount` | Ob bereits eine Fahrzeugliste empfangen wurde und deren Anzahl |
| `selectedVehicle` | Empfangene Fahrzeugauswahl oder `null`, solange in dieser Verbindung noch nicht gemeldet |
| `reportedSettings` | Ursprünglich empfangene Fahrereinstellungen oder `null`, solange nicht gemeldet |
| `reportedSettingsBytesHex` | Empfangener Einstellungsblock verlustfrei als Hexzeichenfolge; leer, solange nicht gemeldet |
| `effectiveSettings`, `settingsAuthority` | Wirksame Werte und ihre Quelle (`host` oder `driver`) |
| `ready`, `readyToStart`, `readyToEnd` | Aktuelle vom Client gemeldete Bereitschaft |
| `trackPosition`, `trackValid`, `offTrack` | Aktuelle rohe Positions-/Streckenmeldungen; Modulposition nur bei passendem Modulplan interpretieren |
| `currentLap`, `finishedLap`, `rawLapCount` | Rohe Appzähler und Anzahl erhaltener Rundeneinträge; keine zusätzlichen bestätigten Runden daraus buchen |
| `horn`, `hornOn`, `hornServerTime` | Appversionsabhängige rohe Hupenwerte; `hornServerTime` ist der unveränderte Appwert, keine garantierte Millisekundenuhr |
| `receivedUpdates`, `lastUpdateAgeMs` | Anzahl akzeptierter Fahreränderungen und Alter der letzten Änderung; Alter vor erster Änderung `null` |

`selectedVehicle` enthält `vehicleId`, `address`, `name`,
`calibrationVersion`, `ownerPlayerId`, `complete` und `tuning` mit
`gearboxId`, `brakesId`, `tiresId`, `boostId`, `hornId`, `tankId`.
Die Besitzerkennung stammt aus dem Profil und ist keine vom Host geprüfte
Eigentumsbestätigung. Teilekennungen sind keine aufgelösten Produktnamen.
Die Kalibrierungsversion ist **keine Fahrzeugfirmwareversion**.

Beide Einstellungsobjekte enthalten, sofern vorhanden, `driveMode`, `tireWearMode`,
`steeringMode`, `steeringAssistMode`, `brakeAssistMode`, `tireMultiplier`,
`fuelMultiplier` und `wallContact`. Die Multiplikatoren sind Gleitkommazahlen.
Bei aktivierter Option kann die App die wirksamen Werte vorgeben.
[Übernahme und Grenzen](#fahrhilfen-für-challenges-ab-02188)

### Weitere Abschnitte

`versions.values`: pro Platz `index`, `hash` (acht kleine Hexzeichen),
`advertisedVersion`, `name` (bekannter Nachrichtentyp oder `null`) und
`negotiatedVersion`. Unbenutzte Plätze mit Hash `00000000` bleiben erhalten.
Die ausgehandelte Version ist von der Carrera-Appversion zu unterscheiden.

`vehicles.values`: vollständige zuletzt gültig empfangene Fahrzeugliste,
höchstens 128 Einträge, seitenweise. Pro Eintrag `index`, `ownerPlayerId`,
`vehicleId`, `address`, `name`, `calibrationVersion`, `complete`.
Dies sind gespeicherte Appprofile, **keine Liste gerade verbundener Autos**.
Eine neue Liste ersetzt die vorherige; die ausgewählte Fahrzeugkonfiguration
mit Tuning steht unabhängig davon im Profil.

`laps.values`: gegenwärtige rohe Rundeneinträge einschließlich durch den
Mindestzeitfilter zurückgewiesener Einträge. Pro Eintrag `index`,
`rawLapNumber`, `rawSeconds`, `rawPenaltySeconds`, `distanceRaw`,
`bytesHex`, `accepted`, `acceptedLapNumber` (bei Zurückweisung `null`).
Alle drei Gleitkommawerte sind unveränderte Appwerte; Zeitangaben hier in
**Sekunden**. Für `distanceRaw` ist keine physikalische Einheit zugesichert.
`bytesHex` enthält exakt die 16 empfangenen Bytes des Rundeneintrags.
`acceptedLapNumber` berücksichtigt Mindestzeit und bei freien Strecken
die experimentelle Mindestdistanz, sofern `track.lapDistanceEnabled` aktiv ist.
`track.lapDistanceTolerancePercent` bleibt beim Ausschalten gespeichert.
`provisional: true` bezeichnet einen Rundeneintrag, dessen Distanz noch gegen
die gemeinsame Referenz geprüft wird. Eine verfrühte Überfahrt kann als
`rejectionReason: "minimum_lap_distance"` erscheinen. Sie verschiebt den
Messbeginn für die nächste gültige Runde nicht. App und C-Host können deshalb
unterschiedliche Rundenzähler anzeigen. Bei einem Rundenrennen bleibt das
Ziel in gewerteten Runden maßgeblich. NanoTimer erhält erst nach der
Distanzprüfung die gewerteten Runden. Falls ein sehr kurzer Lauf zu wenig
vergleichbare Messungen liefert, arbeitet die Wertung mit der Mindestzeit.
Diese Diagnoseseiten sind kein zweiter Rundenzähler und kein Änderungsarchiv:
zum Buchen weiterhin `crossing` und `lap-correction` verwenden. Die App kann
Einträge ändern, entfernen oder ihre Liste neu übertragen; deshalb Seiten
an `lapRevision` binden. Die vorhandene Grenze von 1024 Rundeneinträgen je
Fahrer bleibt bestehen.

Nicht endliche Gleitkommawerte werden als `null` ausgegeben und bleiben über
die ergänzenden Rohbytes erkennbar. Ungültiger UTF-8-Text wird als `null` mit
zusätzlichem `<Feldname>BytesHex` ausgegeben; gültiger Text wird unverändert
übertragen. Fehlende Meldungen nicht durch angenommene Messwerte ersetzen.

Nicht enthalten sind Kennwörter, Kanalschlüssel oder ungeprüfte rohe
Anmeldeobjekte. Im bisher ausgewerteten Carrera-Lobbyprotokoll fehlen
Akkustand, Fahrzeugfirmwareversion, laufende Geschwindigkeit, Gasstellung,
Lenkwinkel, Temperatur, aktuelle Tankfüllung, aktueller Reifenverschleiß und
Handymodell. Dafür werden keine Messwerte erfunden.

## Fehlerbehandlung und Betreiberabnahme

| Fehler | Behandlung |
| --- | --- |
| `issuer_unavailable` | Gültiger öffentlicher Prüfschlüssel fehlt; Freigabedienst prüfen |
| `mode_inactive` | Am ESP Externe Zeitnahme auswählen |
| `room_leader_required` | Mit dem raumerstellenden Host verbinden |
| `invalid_grant`, `challenge_expired`, `grant_replayed` | Anmeldung neu aufbauen und Backend prüfen |
| `authentication_failed` | Hostkennwort erneut abfragen, keine endlosen Versuche |
| `readers_full` | Doppelte Verbindungen und offene Ansichten prüfen. Keine parallelen Neuverbindungen starten. |
| `busy` | Sitzung beibehalten. Bei bestätigtem `503 busy` wartet `openLobbyWhenReady()` vor dem nächsten Öffnungsversuch. Vor Start oder Wiederholung den aktuellen Zustand prüfen. |
| `director_busy` | Andere Rennleitung aktiv. Weiter lesen und keine automatische Übernahme versuchen. |
| `configuration_changed`, `race_changed` | Gerätezustand neu lesen und Benutzerentscheidung erneuern |
| `configuration_requires_idle` | Explizit vormerken oder Leerlauf abwarten |
| `sequence_conflict`, `sequence_replayed`, `invalid_proof` | Kanalzustand oder Manipulation prüfen, keine Befehlsfolge erfinden |
| `storage_failed` | Änderung nicht bestätigt; Zustand prüfen und sichtbar melden |

Vor Freigabe einer Betreiberintegration prüfen:

1. Die eigene `.p12` funktioniert am echten Dienst; fehlende, fremde,
   abgelaufene und gesperrte Zertifikate werden abgewiesen.
2. Falscher Ursprung, manipulierte Signatur, fremder Browserschlüssel und
   wiederverwendete Geräteanfrage ermöglichen keinen Zugriff.
3. Optionales Hostkennwort funktioniert. Neuladen ersetzt die eigene Verbindung.
   Nur eine externe Rennleitung hält die Reservierung. Transportwiederholungen
   führen keinen Befehl doppelt aus.
4. Sechzehn Fahrer treten nacheinander bei und eine Rennleitungsansicht liest
   parallel. Training/Rennen, Ampel, Runden-/Zeitvorgaben, Strecke und Ergebnisse
   stimmen mit dem bestätigten ESP-Zustand überein.
5. Unterbrechungen und Bootwechsel sind sichtbar. Wiederaufgenommene Messungen
   werden anhand ihrer Kennung genau einmal gebucht. Datenlücken bleiben sichtbar.
6. Nach einem Fehler zwischen Schließen und Öffnen zeigt die Zeitnahme
   den tatsächlichen Lobbyzustand. Prüfe [die Fälle für „Erneut versuchen“](PRUEFSTAND.md#lobby-nach-einem-unterbrochenen-neustart)
   einschließlich einer ausgebliebenen Antwort und gesperrter Startfreigabe.

Die Projektprüfungen vergleichen unabhängige Kryptographieimplementierungen
und verwenden für die lokale Geräteprüfung einen vorübergehenden Testaussteller.
Das ersetzt keine Abnahme der echten `.p12` gegen den produktiven Dienst.
Das PHP-Beispiel ist eine Integrationshilfe; die jeweilige Backendumgebung
muss es mit ihrer Zertifikatsdatei und ihrer tatsächlich bestätigten URL prüfen.

## Geschützte Laufdateien

Der ESP lädt einen abgeschlossenen Lauf als `.chost` herunter. Die Datei enthält einen signierten Kopf und verschlüsselte Blöcke mit den Originaldaten. Aktive Betreiberzertifikate können auch Dateien öffnen, die vor der Ausstellung ihres Zertifikats erstellt wurden. Der Freigabedienst erhält dafür den signierten Kopf.

Die Zeitnahme prüft und öffnet die Datei in ihrem Backend. Dort bleiben die `.p12` und der vom Freigabedienst abgerufene Dateischlüssel. In `backend-example.php` zeigt `chost_unlock_protected_run`, wie der Kopf mit dem bestehenden Betreiberzertifikat an den Freigabedienst übergeben wird. Den Schlüssel nur im Speicher für diesen Import halten.

`openProtectedRun(bytes, { unlock, expectedDeviceKeyId })` aus `chost-client.mjs` prüft die Geräte-Signatur, die Reihenfolge der authentifizierten Blöcke, die Länge und die SHA-256-Prüfsumme. `unlock` erhält `{ schema: 1, header }` und liefert `{ schema: 1, headerSha256, key }`. `bytes` ist ein `Uint8Array` oder `ArrayBuffer`. Bei einem bekannten Host `expectedDeviceKeyId` aus dem authentisierten Geräteprofil vorgeben, damit der Import den Lauf diesem Host zuverlässig zuordnet.

Nach erfolgreicher Prüfung enthält `original` die unveränderten Bytes und `metadata` die signierten Angaben. `metadata.format` bezeichnet einen lokalen Journalexport (`chost-ndjson`) oder einen kompletten NanoTimer-Archivexport (`chost-archive-json`). Das Backend nutzt `POST https://silentserver.eu:47890/chost/api/v1/operators/export-unlock` mit seiner Betreiber-P12. Der Freigabedienst entscheidet anhand der aktuell gültigen Zulassung. Die Betreiberkennung ist kein Bestandteil des Datei-Headers.

Am C5 mit lokal installierter Firmware 0.2.123 geprüft. Sobald der öffentliche Schlüssel des Freigabedienstes auf dem ESP gespeichert ist, lassen sich lokal gespeicherte Läufe auch nach einem Neustart ohne Internet verschlüsselt herunterladen. Die zertifizierte Zeitnahme ruft den Entschlüsselungsschlüssel online ab.

## Standards

- [PKCS#12, RFC 7292](https://www.rfc-editor.org/rfc/rfc7292.html)
- [Gegenseitige Zertifikatsprüfung, RFC 8705](https://www.rfc-editor.org/rfc/rfc8705.html)
- [JWS, RFC 7515](https://www.rfc-editor.org/rfc/rfc7515.html)
- [JWE, RFC 7516](https://www.rfc-editor.org/rfc/rfc7516.html)
- [ECDH und Concat KDF, RFC 7518](https://www.rfc-editor.org/rfc/rfc7518.html)
- [JWK-Thumbprint, RFC 7638](https://www.rfc-editor.org/rfc/rfc7638.html)
- [Lokale Netzwerkberechtigung in Chrome](https://developer.chrome.com/blog/local-network-access)

Das C-Host-Profil definiert die konkreten Nachrichtenbindungen. Es ist kein
vollständiger OAuth- oder DPoP-Server und behauptet keine solche Konformität.
