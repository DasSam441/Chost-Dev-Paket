# Prüfstand der Betreiberanbindung

## C-Host 0.2.191 · Folge 393 · IPv6 nach einer WLAN-Wiederverbindung

Die Schnittstelle der externen Zeitnahme ist unverändert. Die lokalen
Prüfungen der Rennleitung und des Browsermoduls bestanden. Auf dem
Standard-ESP32-C5 mit 8 MB wurde mit dem identischen WLAN-Code im
Prüfstand 392 die WLAN-Verbindung einmal getrennt und
die WLAN-Schnittstelle zweimal vollständig neu aufgebaut. Der C5 erhielt
in der Prüffassung jedes Mal eine globale IPv6-Adresse. Nach der ersten
Antwort erreichten jeweils fünf von fünf weiteren IPv6-Pings das Gerät.
Die Portalbestätigung war nachgestellt. Ein HTTPS-Abruf über eine echte
Hostliste und ein Rennen mit externer Zeitnahme wurden dabei nicht geprüft.
Die reguläre 0.2.191 (393) bestand Flash-Abgleich, Selbsttest, neun USB-Prüfungen
und den Aufruf von `/rennen` über WLAN.

## C-Host 0.2.190 · Folge 390 · Audio und Fahrer-Cockpit

Die Schnittstelle für die externe Zeitnahme bleibt unverändert. Die Tests
der Rennleitung und des Browsermoduls mit lokalen Prüfdaten bestanden.
Der Standard-ESP32-C5 mit 8 MB startete mit 0.2.190, Folge 390. Die
Flashprüfung, der Selbsttest und neun USB-Prüfungen waren erfolgreich.
Das Gerät war nicht mit dem WLAN verbunden. Ein Rennen mit externer
Zeitnahme und die hörbare Ausgabe auf einem Endgerät wurden nicht geprüft.

## C-Host 0.2.189 · WLAN und externe Zeitnahme

Der ESP32-C5 mit 8 MB erhielt in der isolierten Prüffassung nach einem
WLAN-Abbruch nach 2,0 Sekunden wieder eine IPv4-Adresse. Blieb das WLAN
verbunden und fehlte nur die Adresse, dauerte es 9,2 Sekunden. Bei
unterdrückter erster DHCP-Wiederholung waren es 21,9 Sekunden. Die Hostseite
war danach über die IP-Adresse und den lokalen Namen erreichbar. Über
`.local` dauerte der Seitenaufruf nach mehreren erzwungenen Neuverbindungen
auf dem Testrechner zweimal rund 10,6 Sekunden.

Die Tests der Rennleitung und des Browsermoduls mit lokalen Prüfdaten
bestanden. Die Schnittstelle bleibt unverändert. Einen laufenden extern
gesteuerten Rennbetrieb beim Wechsel zwischen Mesh-Zugangspunkten haben
wir nicht geprüft.

## HTTPS-Adresse aus dem SilentServer-Konto · C-Host 0.2.188

Für die [Kontoanmeldung und Hostliste](HOST-VERKNUEPFUNG.md) wurden die
JSON-Beispiele und das Zusammenspiel von [Geräteauswahl](timing-address.mjs)
und [Browsermodul](chost-client.mjs) unter Node.js mit simulierten Antworten
geprüft. Die Auswahl blieb nach einer Änderung der Reihenfolge und der
Adresse beim selben Gerät. Das Modul rief `/timing/v2/info` über HTTPS
auf Port 8443 auf.

Die acht Tests decken unter anderem Netzunterbrechung, Zeitüberschreitung,
HTTP 429 und 503, `Retry-After`, fehlende Adressen, Kontowechsel sowie
entfernte Geräte ab. Nach einer verlorenen Antwort auf einen Lobbybefehl
sendete der Client dieselbe verschlüsselte Anfrage mit derselben Sequenznummer.
Die Tests verwendeten weder ein echtes Portal-Konto noch ein produktives
Betreiberzertifikat. Sie prüfen den Aufruf im Browsermodul, nicht die
Erreichbarkeit eines bestimmten Geräts im Heimnetz.

## C-Host 0.2.188 auf dem ESP32-C5 mit 8 MB

Das [Browsermodul](chost-client.mjs) lief unter Node.js gegen eine isolierte
Prüffassung mit Folge 388 und lokalem Testaussteller. Das Beispiel für die
[Challenge ohne Fahrhilfen](README.md#fahrhilfen-für-challenges-ab-02188)
und das erneute Zulassen persönlicher Einstellungen wurden am Gerät geprüft.
Der Wert blieb nach einem Neustart erhalten. Der Host wies ungültige Typen,
veraltete Revisionen, reine Lesezugriffe und Änderungen ohne Reservierung ab.
Mit einem Prüfclient lieferte das Profil je nach Vorgabe die Fahrhilfen des
Fahrers oder des Hosts. Bei belegter Lobby blieb die Änderung gesperrt.
Eine vorgemerkte Änderung wurde nach Verlassen der Lobby übernommen.

Vier [WLAN-Unicast-Ziele](WLAN-UNICAST.md) auf einem Rechner empfingen die
Daten der gewählten Profile. Ein doppeltes Ziel wurde abgewiesen.
Eine reale Lampe oder LED-Matrix war nicht Teil dieses Tests.
Die Prüfungen verwendeten weder ein produktives Betreiberzertifikat noch
einen aufgezeichneten Lauf. Das signierte Ergebnisformat blieb unverändert.

## WLAN-Startampel · C-Host 0.2.187

[Empfänger für den ESP32](ChostAmpel/ChostAmpel.ino) und [UDP-Protokoll](WLAN-STARTAMPEL.md).
Das Sendeformat der Firmware und die fünf JSON-Beispiele wurden abgeglichen.
Die Empfangslogik wurde mit allen fünf Befehlen, Wiederholungen, alten
Sequenznummern, Kennungswechseln und Fehlerantworten geprüft. Der Sketch
kompiliert für ESP32-C5 mit 8 MB, Arduino-ESP32 3.3.12 und ArduinoJson 7.4.3.
Der Beispielsketch wurde nicht an einer realen LED-Anzeige erprobt.

## C-Host 0.2.187 auf dem ESP32-C5 mit 8 MB

Das [Browsermodul](chost-client.mjs) hat über `GET /timing/v2/info`
am Standard-C5 Firmware `0.2.187` (Folge 387), `chost-timing` v2 und
15 Funktionen abgefragt. Die Prüffassung führte die Versionszähler des
Updaters getrennt.

Mit einem und zwei Prüfclients gelangen vier automatische Starts und
ein manueller Start. Bei diesen Läufen waren die Aufzeichnung und der
Versand an die WLAN-Ampel ausgeschaltet. Die Tests der externen
Rennleitung mit lokalen Prüfdaten bestätigten die Ausgabe von `race`,
den Erhalt der Startart bei einer Änderung der Rundenzahl und die
Rückkehr zur manuellen Freigabe bei ausdrücklicher Wahl von `race`.
Die externe Auswahl von `automatic` wurde abgelehnt.

Die Tests des Browsermoduls mit lokalen Prüfdaten bestanden. Die letzte
vollständige Prüfung mit Betreiberzertifikat am Gerät ist unter
[0.2.171](#c-host-02171-auf-dem-esp32-c5-mit-8-mb) dokumentiert.

## C-Host 0.2.186 auf dem ESP32-C5 mit 8 MB

Am 26. Dezember 2026 lief der lokale Stand mit Folge 386 auf dem Standard-C5.
Die Prüffassung speicherte die Versionszähler des Updaters getrennt.
Das [Browsermodul](chost-client.mjs) las unter Node.js die reale Antwort von
`GET /timing/v2/info` im lokalen Netzwerk. Der C5 meldete Firmware
`0.2.186`, Protokoll `chost-timing`, Version 2 und 15 Funktionen, darunter
`event-stream-v1`, `lap-preview-v1`, `signed-results-v1`,
`session-restart-v1`, `lobby-control-v1` und `run-archive-v1`.

Die folgenden Prüfungen liefen mit lokalen Testdaten.

- Die Firmwaretests bestätigten Runden mit 1.800, 1.801, 3.600 und 3.601
  Sekunden sowie den anschließenden regulären Lauf. Der Eventprüfer
  akzeptiert pro gewerteter Runde 1 bis 86.400.000 ms.
- Die Tests des Browsermoduls prüften unter anderem das Fortsetzen des
  Ereignisstroms, die Zuordnung vorläufiger Runden, Archivabrufe und die
  Verifikation signierter Abschlüsse einschließlich Korrekturen.

Der Geräteabruf prüfte die öffentliche Auskunft. Für diesen Stand gab es
keinen neuen Durchlauf mit Betreiberzertifikat, echter Rennsteuerung
oder einem Upload ins öffentliche Archiv. Die frühere zertifizierte
Geräteprüfung ist unter [0.2.171](#c-host-02171-auf-dem-esp32-c5-mit-8-mb)
dokumentiert.

## Lobby nach einem unterbrochenen Neustart

Am 23. Dezember 2026 wurden die Lobbybefehle und die Freigabebedingungen
im Quellcode von **0.2.179 und 0.2.182** verglichen. Beide Versionen speichern
den Lobbyzustand. In einem lokalen Test mit dem [Browsermodul](chost-client.mjs)
und vorgegebenen Antworten bestand der [beschriebene Ablauf](README.md#nach-rennende-die-lobby-wieder-öffnen)
alle sieben Prüffälle. Geprüft wurde die Befehlsfolge. Die Anzeigen in der
Tabelle sind Vorgaben für die Oberfläche der Zeitnahme. Der Test lief ohne
angeschlossenen C-Host. Die [Geräteprüfung mit 0.2.171](#c-host-02171-auf-dem-esp32-c5-mit-8-mb)
ist separat dokumentiert.

| Prüffall | Erwartetes Verhalten der Zeitnahme |
| --- | --- |
| `restartSession()` bestätigt `lobbyOpen=true` | Fahrer zum Beitritt auffordern. Kein zusätzliches Schließen oder Öffnen. |
| `closeLobby()` gelingt, danach liefert `snapshot()` ein bestätigtes `503 busy` | „Lobby geschlossen“ anzeigen. Bei „Erneut versuchen“ den Zustand prüfen, die fehlende Abfrage nachholen und die weiterhin gewünschte Lobby öffnen. |
| Die Öffnungsantwort geht verloren | Die ausstehende Anfrage mit `retryPending()` klären. Bei bestätigter Öffnung keinen zweiten Öffnungsbefehl senden. |
| Das Öffnen liefert erst ein bestätigtes `503 busy`, dann Erfolg | `openLobbyWhenReady()` wiederholt das Öffnen auf derselben Verbindung. Erst nach Bestätigung „Auf Fahrer warten“ anzeigen. |
| Das Zeitfenster endet und die Lobby ist noch geschlossen | Erneuten Versuch anbieten. Auch ein wieder laufender Datenstrom ist keine Bestätigung der Öffnung. |
| Beim erneuten Versuch haben sich Lauf oder Konfiguration geändert | Den aktuellen Stand anzeigen und eine neue Entscheidung abwarten. |
| `canReady=false` bleibt bestehen | Auch nach Ablauf der Wartezeit kein `ready(true, …)` senden. |

## C-Host 0.2.171 auf dem ESP32-C5 mit 8 MB

Am 16. Dezember 2026 startete die reguläre Anwendung mit Folge 371 auf
dem Standard-C5. Die Geräteauskunft meldete `session-restart-v1`. Die
Seiten für Kiosk, Rennleitung und Race Monitor sowie der Lobby-Status
wurden direkt vom Gerät abgerufen.

Für die folgenden Tests lief eine separate Prüffirmware desselben
Quellstands mit temporärer Betreiberfreigabe und isoliertem Laufarchiv.

- Eine zertifizierte Live-Sitzung mit einem Ereignisstrom blieb über
  zwei Läufe aktiv. Das Browsermodul wiederholte beide Versuche. Beide
  `endedSessionId` stimmten mit den signierten Abschlüssen überein.
- Der Prüfstand hielt den Archivschreiber an. Nach dem ersten Versuch
  blieb `canReady` wahr, nach dem zweiten war es falsch. Die geschlossene
  Lobby meldete `busy`. Zwanzig Aufrufe von `openLobbyWhenReady()` am
  selben Client teilten sich einen Vorgang mit einem Wartehinweis.
  Nach der Freigabe öffnete sich die Lobby automatisch.
- Chrome zeigte für einen simulierten Museumsfahrer-Fahrplatz Tempo,
  Akku, je eine gewertete Runde und die Bestzeiten 8,375 und 8,625 Sekunden.
  Beide lokalen Laufberichte, die Rundendaten und der Abschlussgrund
  `session_restarted` stimmten. Der C5 lief ohne Neustart. Die Zähler
  für verlorene Ereignisse und Empfangsüberläufe stiegen nicht.

Die Tests mit 0.2.171 verwendeten ein lokales Archiv. Ein erneuter
Upload zum öffentlichen NanoTimer-Archiv war nicht Bestandteil dieser
Prüfung. Die 25 Firmware-Prüfprogramme, 166 Webtests, 111 Python-Tests
und die Tests des Browsermoduls bestanden.

[Neuheiten und Einbindung](README.md#neu-in-02171)

## Falscher Rennabschluss im RaceClub mit C-Host 0.2.168

Ich habe den **falschen Rennabschluss im aktuell ausgelieferten RaceClub-Code mit den Daten aus dem Export reproduziert**. Beim Neustart merkt sich der RaceClub nur die IDs der Läufe, deren Daten er schon gesehen hat. Die verspäteten Runden des gerade geschlossenen Laufs rutschen durch diesen Filter. Beim Ergebnis prüft der RaceClub anschließend die **Konfigurationsrevision**, die bei zwei Läufen mit denselben Einstellungen gleich ist. So übernimmt er das alte Ergebnis, obwohl er bereits eine andere Sitzungs-ID für den neuen Lauf erhalten hat. Mit einem Filter auf diese neue ID blieb die Ansicht im Test korrekt auf „Warten“. [RaceClub-Code](https://carrera-hybrid-racing-club.de/_app/BzqtKEWP.js)

[Kennungen und Zuordnung nach „Nochmal fahren“](README.md#laufzuordnung-nach-einem-lobby-neustart)

## Direkte IPv6-HTTPS-Zeitnahme mit C-Host 0.2.168

Auf einem Standard-ESP32-C5 mit 8 MB wurden die Installation und die
Wiederverwendung des vorhandenen HTTPS-Zertifikats geprüft. Der Geräteanschluss
antwortete mit gültiger Zertifikatsprüfung und HTTP 200 auf `info` und
`challenge`. Die Browser-Vorabfrage für `connect` lieferte HTTP 204. NanoTimer
zeigte auf dem iPad im Testrennen „Rennen läuft“ aus dem authentifizierten
`director`-Abruf. Mit 0.2.168 liefen 25 Firmware-Kerntests und 147
Firmware-Webtests erfolgreich. Der RaceClub-Befund oben stammt aus einer
separaten Reproduktion mit exportierten Ereignissen.
[Verbindung und Grenzen](README.md#direkter-https-zugriff-über-ipv6)

## C-Host 0.2.163 und NanoTimer-Kompatibilität

Mit Firmware 0.2.163 liefen die 24 portablen Firmware-Testprogramme und
143 Webtests. Die Installation und der eingebettete Selbsttest wurden auf
dem Standard-ESP32-C5 mit 8 MB geprüft. Ein durchgeführtes Rennen über zwei
physische Hosts ist damit nicht belegt.

Im Standalone-Betrieb ist die Raumsteuerung per Betreiber-API deaktiviert.
Der NanoTimer-Webplayer übersprang die Geräte-Raumabfrage in einem Test mit
simuliertem Host. Die separate öffentliche Raumliste bleibt davon unabhängig.
Der physische ESP32 bestätigte die Modusflags über `GET /timing/v2/info`.
Für den verschlüsselten Raum-RPC in diesem Modus wurde die Fehlerantwort im
Quellcode geprüft.

Mit Firmware 0.2.149 wurden NanoTimer-Laufliste und Detailabruf mit verifizierter
SHA-256-Prüfsumme am Standard-C5 mit 8 MB gegen den produktiven Archivdienst
geprüft. Der Browsermodultest deckt den Archivabruf und die Ablehnung bei
falscher Prüfsumme oder unvollständiger Übertragung ab.

## Gelbe Flagge über die externe Zeitnahme mit Firmware 0.2.139

Der Browsermodultest prüft `control` mit `action: "yellow-flag"` für Setzen
und Aufheben mit `restartLights: true`, `false` oder ohne dieses Feld.
Ein isolierter Test des Befehls prüft Rechte, Rennleitungssperre,
Konfigurationsrevision, Laufkennung und ungültige Argumente. Der Rennleitungsprüfstand
prüft an beiden Carrera-Nachrichtenformaten beide Überschreibungen,
die Ampeleinblendung, das Ende der Gelbphase bei Grün und die weiterlaufende
Rennuhr. Beide Überschreibungen lassen die Einstellung unverändert.

## Getrennte Lobbynamen mit Firmware 0.2.138

Die Betreiberprüfungen decken den separaten Namen, die lokale Namenswahl,
die unveränderte Schreibsperre für `lobbyName` und den Rückfall auf den
lokalen Namen durch `externalLobbyName: ''` ab.
Am physischen C5 wurde der Zeitnahmename über eine zertifizierte Sitzung
gesetzt. Die Carrera-Raumsuche lieferte den jeweiligen Namen nach Wechseln
in beide Betriebsmodi. Beide Namen wurden unabhängig gespeichert.

## Hostnamen und Fahrertyp mit Firmware 0.2.137

Der Betreiberprüfstand prüft die Ablehnung aller vier Namen, vollständige
Konfigurationen mit identischen Namen sowie erlaubte Rennänderungen. Die
Webtests prüfen Personen- und Robotersymbole mit zugänglichen Beschriftungen.
Der aktive C5 lehnt alle vier Änderungen über einen zertifizierten Betreiber
auch mit `defer: true` ab. Der einmalige Reset und das Beibehalten späterer
lokaler Änderungen beim Neustart sind am Gerät bestätigt.

## Streckentöne in der Laufauswertung mit Firmware 0.2.136

Die Webtests prüfen den Eintrag je ausgelöstem Ton und Teil in der
normalen Laufansicht. Die Fahrerfilterung bezieht sich auf die gespeicherten
Bestätigungen. Der Laufbericht enthält Fahrer, Runde, Teilnummer und Zeit.

## Abgespielte Streckentöne mit Firmware 0.2.135

Die Webtests prüfen die rote Markierung und die Bestätigung an den Host beim
Start des Streckentons. Eine Warnung bei gesperrtem Ton und eine Nachmeldung
führen zu keiner Bestätigung. Sie prüfen außerdem mehrere Teilnummern, einen
abweichenden Streckencode, das Ende der Anzeige und den separaten CSV-Export.

## Einzelstart und Neustartampel mit Firmware 0.2.133

Der Protokolltest reproduziert die vorzeitige Freigabe mit 0.2.132. Er prüft
für beide App-Protokollformate, dass `driver-started` nach der getrennten
Fahrzeugbestätigung eintritt. Runden- und Zeitrennen sind abgedeckt.
Der Neustarttest prüft die Flaggenphasen Gelb, Neustart und Aus sowie die
durchlaufende Rennuhr, einen Rennabbruch und einen Wiederbeitritt während
der Ampelphase. Der Betreiberprüfstand prüft den neuen Konfigurationswert.
Beide signierten Installer-Kataloge führen 0.2.133, Folge 333.

## Fahrzeugabfrage und lokale Lobby mit Firmware 0.2.130

Am physischen ESP32-C5 im Modus Externe Zeitnahme mit einer echten
zertifizierten Lesefreigabe geprüft. Ein Testclient meldete neun Autos mit
derselben Carrera-Modellkennung. Die verschlüsselte Abfrage lieferte neun
eindeutige Fahrzeugkennungen über zwei Seiten. Eine veraltete Seitenrevision
wurde abgewiesen. Nach dem Abmelden war die Liste nicht mehr abrufbar. Die
ehemalige Verwaltungsseite war entfernt. Bei diesem Gerätetest waren
Manufacturer Tags ausgeschaltet. Die Betreiberprüfungen decken die
getrennte Fahrzeugkennung und die Herstellersicht zusätzlich ab.

Die zertifizierte Rennleitung schloss und öffnete die lokale Lobby. Die
Lesefreigabe konnte sie nicht schließen. Die manuelle Startfreigabe wurde
bei geschlossener Lobby verweigert und nach dem Öffnen bestätigt. Der
Ausgangszustand wurde wiederhergestellt, ohne ein Rennen zu starten.
Beide signierten Installer-Kataloge führen 0.2.130, Folge 330.

## Fahrzeugimport und lokale Lobby mit Firmware 0.2.129

Am physischen ESP32-C5 im Modus Externe Zeitnahme geprüft. Zwei Testfahrzeuge
mit derselben Carrera-Modellkennung und unterschiedlichen Bluetooth-Adressen
standen nach zwei Lobbybeitritten jeweils einmal im Fahrzeugbestand. Der
Bestand war nach der Abmeldung abrufbar. Die Testregistrierung wurde entfernt.

Mit echter Betreiberfreigabe über den verschlüsselten Kanal wurde die lokale
Lobby geschlossen und wieder geöffnet. Eine reine Lesefreigabe wurde beim
Schließversuch abgewiesen. Die manuelle Startfreigabe war bei geschlossener
Lobby gesperrt und nach dem Öffnen möglich. Der Ausgangszustand wurde
wiederhergestellt. Beide signierten Installer-Kataloge führen 0.2.129,
Folge 329.

## Manufacturer Tags mit Firmware 0.2.110

Am C5 in zwei Neustartzuständen geprüft. Der mit dem Betreiberzertifikat
aufgebaute Kanal lieferte bei ausgeschalteter Option die Originaladresse
und bei eingeschalteter Option die erzeugte Kennung. Snapshot und
Clientprofil stimmten überein. Die Bluetooth-Zeitschleife zeigte dieselbe
Kennung für den Testfahrer und lieferte für eine gezielte Testdurchfahrt
eine erzeugte Kennung in zwölf Hexadezimalzeichen.

Die C++-Prüfung deckt Fahrzeugkatalog, Runden, Abschlussdaten,
unterschiedliche Hersteller und die unbekannte Herstellerkennung ab.
Ein weiterer Protokolltest prüft die sofortige Ergebnisfreigabe mit einem
zweiten Handy in der Fahrzeugauswahl für Carrera 1.2.6 und 1.2.8.
Die Geräteprüfung nutzte Testclients sowie eine Bluetooth-Testdurchfahrt.
Beide USB-Paketwege bestätigen die Firmware 0.2.110.

## Boxengassenstatus mit Firmware 0.2.101

Carrera 1.2.8, Build 294, meldet Status und Spur der Boxengasse. Gemischter
Protokolltest mit und ohne das zusätzliche Fahrerfeld, einschließlich
weiterer Rundenmessung und Ablehnung ungültiger Statuswerte. Am physischen
C5 wurde die Protokollwahl mit beiden Lobby-Suchpaketen geprüft. Beide
USB-Paketwege sind veröffentlicht.

## Fake-Host-Namen und Lobbybereitschaft mit Firmware 0.2.98

Am C5 mit produktiver Zertifikatsfreigabe beide Namen gesetzt und im
Carrera-Protokoll 1.2.8 geprüft. Die über das Webformular gespeicherten
Namen wurden über die zertifizierte Schnittstelle und im Carrera-Protokoll
1.2.6 zurückgelesen. Beim Umbenennen blieb die Startfreigabe erhalten.

Eine Fertig-Meldung markierte den Fahrer als bereit, während der manuelle
Start auf die Freigabe wartete. Der Protokolltest reproduzierte vor der
Korrektur eine verworfene Fertig-Meldung während der Lobbysynchronisierung.
Danach startete der Wechsel in die Fahransicht nach der Synchronisierung
für beide Versionsformate. Auch der spätere Einstieg in ein laufendes
Training wurde geprüft. Sieben gespeicherte Läufe blieben erhalten.

## Schnelle Rundenanzeige mit Firmware 0.2.97

Der C++-Test speiste 1279 gemessene Runden für 16 Fahrer ein. Jede frühe
Meldung entsprach der zum Flash-Schreiben eingereihten Runde. Startmarken
ohne Rundenzeit wurden ausgefiltert. Korrekturen behielten den Verweis auf
die ursprüngliche Messung.

Das Browsermodul prüfte frühe Meldung, bestätigten Datensatz mit gleicher
Kennung, Unterdrückung später und doppelter Vorschauen, Abbruchbereinigung
und Verbindung mit älterer Firmware. Der C5 akzeptierte mit produktiver
Zertifikatsfreigabe die Vorschauoption und stellte den normalen Ereigniskanal
nach Verbindungsabbruch wieder her. Alle sieben vorhandenen Läufe blieben
erhalten. Die Rundenprüfung verwendete Testdaten.

## Signierte Abschlussergebnisse mit Firmware 0.2.96

C++ und Browsermodul haben dieselben signierten Ergebnisse für 16 Fahrer
einschließlich Unicode-Namen, Strafzeiten und Ergebnisrevision geprüft.
Signaturen bleiben beim Speichern und Laden des Zeitnahmejournals erhalten.
Ein alter Journaleintrag ohne Signatur bleibt lesbar. Veränderte Zeiten,
fehlende Ergebnisfelder, ein fremder Geräteschlüssel und eine falsche
Bootkennung wurden abgewiesen.

Der C5 meldete die neue Funktion, der zertifizierte Live-Kanal und die
Rennleitung blieben funktionsfähig. Sieben vorhandene Läufe blieben erhalten.
Die Ergebnisprüfung verwendete Testdaten.

## Verschlüsselter Live-Kanal mit Firmware 0.2.95

Am ESP32-C5 mit dem produktiven Zertifikatsdienst und dem Browsermodul
geprüft. Der ESP schickte neue Konfigurationsereignisse bei offenem Kanal.
Ein zweiter Öffnungsversuch mit demselben Ticket wurde abgewiesen.
Uhrabfrage, Weboberfläche und Rennleitungsbefehl antworteten gleichzeitig.
Nach Schließen des Kanals kamen weitere Ereignisse ab dem alten Cursor an.

Automatisierte Modultests prüfen geteilte Datenrahmen, die Ablehnung
veränderter und wiederholter Rahmen, die Wiederverbindung und das Nachladen
dauerhafter Rundenmeldungen nach einem abgelaufenen Cursor. Die Prüfung
am C5 verwendete Konfigurationsereignisse. Eine Fahrt in der Carrera-App
wurde für diese Version nicht durchgeführt.

## Bluetooth-Adresse mit Firmware 0.2.94

Am 22. November 2026 am ESP32-C5 in Standalone, Bluetooth-Zeitschleife und
Externe Zeitnahme geprüft. `CMD_GET_CONFIG` lieferte WLAN-IP und Hostname als
genau zwei Felder. Geteilte Befehle und vollständige Zeilen funktionierten.
Die Millisekundenuhr der Bluetooth-Zeitschleife und der gleichzeitige
WLAN-Abruf wurden geprüft. Der ESP kehrte mit den vorherigen
Rennvorgaben und erhaltenen Laufeinträgen zur externen Zeitnahme zurück.

## WLAN-IP und Moduswechsel mit Firmware 0.2.93

Am 22. November 2026 auf dem tatsächlichen ESP32-C5 mit dem produktiven
Freigabedienst und einem vorhandenen Prüfbetreiberzertifikat bestätigt.
`info.ipAddress` entsprach bei jedem Neustart der aktiven WLAN-Adresse.
Die zertifizierte Schnittstelle schaltete vom externen Modus über Standalone
und Bluetooth-Zeitschleife wieder zur externen Zeitnahme. Eine Anmeldung mit
reinen Leserechten durfte den Modus nicht umstellen. Außerhalb des externen
Modus waren Messdaten und Raumaktionen gesperrt.

Über die zertifizierte Rennleitung wurden Training, Rundenrennen, Zeitrennen
und Rennen ohne Hostfreigabe einzeln eingestellt und nachgelesen. Der C5
bestätigte anschließend wieder die ursprünglichen Vorgaben sowie die
bestehende Geräteidentität. Alle sieben Laufeinträge blieben erhalten.

## Raumsteuerung mit Firmware 0.2.92

Der C5 verwendete am 22. November 2026 ein vorhandenes Betreiberzertifikat und
den laufenden Vermittlungsserver. Die verschlüsselte Schnittstelle erstellte einen
Raum, lieferte die Einladung und verließ den Verbund. Der C5 trat anschließend
einem zweiten Raum mit vollständiger Einladung bei. Auch nach einer neuen
zertifizierten Anmeldung blieb der Raumstatus auf dem Gast-ESP verfügbar.
Dieser verließ den Verbund über dieselbe Schnittstelle. Reine Leserechte wurden
für alle vier Raumaktionen abgewiesen. Auf dem Gast-ESP blieben die gemeinsamen
Messdaten dem eröffnenden Gerät vorbehalten.

Der Prüflauf bestätigte Erstellen und Beitreten bis zur Registrierung beim
Vermittler. Der zweite Teilnehmer war ein Signalisierungs-Prüfclient. Eine
direkte Fahrverbindung zwischen zwei ESP32 war nicht Teil dieses Prüflaufs.

## Abnahme der externen Zeitnahme mit Firmware 0.2.84

Geprüft am 21. November 2026. Der echte ESP32-C5 wurde vorübergehend auf
„Externe Zeitnahme“ gestellt. Die Prüfung verwendete den produktiven
Freigabedienst und ein bestehendes Prüfbetreiberzertifikat. Betriebsmodus,
Renneinstellungen wurden wiederhergestellt. Sieben vorhandene Läufe sind erhalten.

| Bereich | Prüfung |
| --- | --- |
| Zugang | Zertifikatsfreigabe und verschlüsselter Kanal mit Lese- und Steuerrechten. Reines Leserecht konnte die Rennleitung nicht übernehmen. |
| Konfiguration | Rundenrennen, Zeitrennen und Einzelstart; Startampel und Gelbphase; Modulstrecke, Sektoren, freie Strecke, Mindestzeit und Target-Anzahl; Fahrmodus, Fahrhilfen, Reifen, Kraftstoff, Strafe und Boost. |
| Daten | Echtgerät antwortete auf Snapshot, Uhr, Clientübersicht und Live-Abruf. Automatisierte Läufe prüften die Datenverarbeitung mit Testfahrern und originalen Nachrichtenformaten. |
| Gemeinsam fahren | Echter C5 eröffnete über seine Weboberfläche einen Raum und blieb als zertifizierte Datenquelle erreichbar. An silentserver.eu waren Erstellen, Beitreten und erneuter Beitritt per TLS bestätigt. |
| Grenzen | Extern fehlen Raumsteuerung, Flagge setzen und Rennabbruch. Die Flagge wird als Live-Ereignis übertragen. Ein Lauf über zwei echte ESP32 und die Direktverbindung zwischen ihnen wurden in dieser Abnahme nicht nachgestellt. Beim separaten Versuch mit zwei echten UDP-Adressabfragen lief eine davon in ein Zeitlimit. |

Für die Integrationsabnahme beim Betreiber eine reale Carrera-Sitzung mit
mindestens einem Auto fahren. In der Zeitnahme die Rundenzahlen und Zeiten mit
dem Wiederabruf nach Neuladen vergleichen. Bei gemeinsamem Fahren das Verfahren
mit je einem Fahrer an beiden Standorten wiederholen und die Messdaten am
eröffnenden ESP32 abrufen.

15. November 2026. ESP32-C5, Firmware 0.2.60. Nur die zertifizierte Methode.

- 23 gemeinsame portable Prüfprogramme bestanden; der ergänzte
  Rennleitungsabschluss wurde anschließend gesondert erneut geprüft.
- Native Betreiberprüfungen bestanden: Signaturen, Geräte-/Browserbindung,
  Richtungsverschlüsselung, Manipulationen, wiederholte Anfragen, Ablauf,
  Reservierung, Verbindungsersetzung bei vier belegten Plätzen und strenge
  Konfigurationsprüfung.
- Unabhängiger Vergleich zwischen Mbed TLS und Web Crypto bestanden:
  Schlüsselaustausch, Concat KDF und byteidentische verschlüsselte Nachrichten.
- 69 Python-Prüfungen: erfolgreich, zwei umgebungsabhängig übersprungen.
  Alle sechs Prüfgruppen der Weboberfläche bestanden.
- Am tatsächlichen C5: verschlüsselte Anmeldung, Einstellungen ändern und
  wiederherstellen, identische Wiederholungsantwort, veraltete Revision
  abweisen, reine Leserechte, zweite Rennleitung abweisen, Messzustand,
  Clientdaten, Uhr und Ereignisabruf geprüft.
- 16 nacheinander beigetretene simulierte Carrera-Handys mit App-Profilen
  1.2.6/1.2.8 und genau einer aktiven Rennleitungsansicht geprüft. Einstellungen
  wurden während belegter Lobby vorgemerkt und nach Leerlauf angewandt.
- Der mitgelieferte Browserclient wurde mit Web Crypto gegen den C5 ausgeführt:
  Anmeldung, Snapshot und Wiederverbindung mit gleicher Browserkennung und
  höherem Verbindungszähler. Falsches Hostkennwort wurde abgewiesen, das richtige
  verschlüsselt angenommen. Das ist keine erneute Prüfung aller Browser-
  Netzwerkberechtigungen in einer grafisch geöffneten Drittanbieter-Webseite.
- Alte externe Anschlüsse lieferten 410 ohne Fahrdaten. Ursprüngliche
  Einstellungen, optionaler Kennwortschutz und Freigabeschlüsselzustand wurden
  nach den Prüfungen wiederhergestellt. Temporäre Prüfschlüssel sind entfernt.

Die Geräteprüfung verwendete einen vorübergehend durch die authentifizierte
physische USB-Schnittstelle zugelassenen Testaussteller. Dessen privater
Schlüssel wird nur zur Laufzeit lokal erzeugt und nicht veröffentlicht.
Eine daraus erfolgreiche Anmeldung ist keine produktive Betreiberzulassung.

**Aktualisierung vom 15. November 2026:** Der Server-Codex hat den produktiven
Zertifikatsdienst und das öffentliche Zertifikat aus der unveränderten
Prüfbetreiberanfrage inzwischen bereitgestellt (Servercommit `04f385b`).
Der Schlüsselabruf ist laut Serverprüfung erreichbar; die Freigabeadresse ist
`https://silentserver.eu:47890/chost/api/v1/operators/grant`.
Die frühere 404-Feststellung vom 15. November, 16:09 Uhr Berliner Zeit,
beschreibt den damaligen Stand. Die Client-Gegenprüfung der echten
`.p12`-Anmeldung bis zum ESP32 ist inzwischen bestanden, siehe unten.
Zehnjährige Zertifikatslaufzeit ist im Serverstand `be37303` bestätigt;
kontrollierte Sperrung/Erneuerung ist ebenfalls bestanden. Öffentliche Artefakte und
Auftrag stehen unter N-016 auf GitHub. Keine privaten Dateien hochladen.

Es wurde kein echter Fahrversuch mit Auto für diese Anschlussänderung
behauptet. Der bestehende MRC-Ausgabeweg wurde nicht verändert. Windows und
C3 wurden weder gebaut noch installiert oder gestartet.

## Vollständige echte Zertifikatsstrecke bestanden

Zwölf zusätzliche Prüfgruppen am 15. November 2026:

- Originaler CSR-Schlüssel passt zum serverseitig ausgestellten Zertifikat.
  Eine echte geschützte P12 wird erzeugt und zurückgelesen; falsches
  Paketkennwort wird abgewiesen. Private Dateien bleiben ausschließlich lokal.
- Der C5 hat den produktiven Aussteller-Prüfschlüssel selbst über HTTPS
  bezogen. Geräteidentität und gespeicherter Prüfschlüssel wurden unabhängig
  über die authentifizierte physische USB-Schnittstelle verglichen.
- Öffentlicher TLS-Dienst verweigert fehlende und nicht vertrauenswürdige
  Clientzertifikate. Der gültige P12-Zugang erhält echte Freigaben.
- Echte Freigaben werden unabhängig signaturgeprüft und binden den tatsächlichen
  ESP32, Boot, Browser, Ursprung, Rechte und die Geräteanfrage. Falscher
  Ursprung, fremde Rechte, überlange Sitzung und manipulierte Signatur scheitern.
- Der C5 nimmt die Freigabe verschlüsselt an. Ein kopierter Grant ohne
  passenden Browserbeweis reicht nicht zum Zugriff.
- Rennleitung, Rundenformat, Bereitschaft und identische Wiederholung wurden
  bestätigt. Alle ursprünglichen Einstellungen wurden wiederhergestellt.
- Reines Leserecht liest Messzustand, Uhr, Clientdaten und Live-Ereignisse,
  erhält aber keine Steuerrechte.
- Der ausgelieferte Web-Crypto-Client verwendet die echte P12-gestützte
  Freigabeverbindung und ersetzt seine Verbindung nach dem Neuladen.
- Nach real abgewarteten 60 Sekunden kann ein alter Grant nicht mehr verbinden.
- Falsches Hostkennwort scheitert; richtiges Kennwort und Neuladen funktionieren
  auch über die vollständige produktive Freigabestrecke.
- Ursprünglicher Kennwortzustand und Konfiguration sind wiederhergestellt.
  Der produktive Prüfschlüssel blieb während aller Prüfungen unverändert.

Die zwölf Gruppen enthalten mehrere Gegenbeispiele; sie sind kein Nachweis
eines echten Fahrversuchs. Der Browsermodultest verwendet Web Crypto mit
echtem Backend-Zertifikatsaufruf, keine grafisch geöffnete Betreiberwebseite.
PHP-Integration und die Oberfläche eines noch nicht benannten Drittanbieters
werden dadurch nicht als geprüft behauptet. Die Firmware musste dafür weder
geändert noch erneut installiert werden.

## Zehnjährige Laufzeit und neue öffentliche Kette

Servercommit `be3730353b79b54d47b85d308d4f81ff888c861b` wurde unabhängig
gelesen: Standardausstellung und Erneuerung berechnen zehn Kalenderjahre
einschließlich Schaltjahren, die vereinfachte Verwaltung nennt zehn Jahre.
Die neue öffentliche CA gilt bis 15. November 2046. Ihr SHA-256-Fingerabdruck
stimmt mit der Serverbestätigung überein, ihr öffentlicher Schlüssel ist erhalten.
Mit dieser neuen Kette, dem bisherigen eingeschränkten Clientzertifikat und
ursprünglichem Schlüssel wurde erneut ein echter produktiver Grant und ein
verschlüsselter lokaler C5-Kanal aufgebaut. Bestehende Zugänge funktionieren
damit weiterhin. Das kurze Integrationstestzertifikat ist keine Vorgabe für
produktive Betreiberlaufzeiten.

## Kontrollierte Erneuerung bestanden

Die Erneuerung wurde direkt über GitHub mit dem Server-Codex abgestimmt und
am echten Dienst ausgeführt. Die alte Prüfseriennummer
`15ed91d77f78b1e22cea3865fee462b3308a9589` erhält keine neuen Freigaben mehr
(HTTP 403). Derselbe zuvor aufgebaute lokale verschlüsselte C5-Kanal bleibt
unverändert nutzbar; eine Zertifikatssperre beendet keine bereits gewährte
lokale Sitzung rückwirkend.

Das neue öffentliche Zertifikat
`49fc0f49c39460d6fa2782033129548ec9e6e680` wurde unabhängig geprüft: Signatur
gegen die neue CA gültig, ursprünglicher CSR-Schlüssel erhalten, Laufzeit vom
15. November 2026 bis 15. November 2036, jeweils 18:25:53 Uhr Berliner Zeit.
Das sind zehn Kalenderjahre beziehungsweise 3653 Tage; die CA deckt die
gesamte Laufzeit. Eine eigene neue geschützte P12 erhielt am produktiven
mTLS-Dienst einen echten Grant und konnte einen verschlüsselten C5-Snapshot
lesen. Der ursprüngliche lokale Kanal war auch danach weiter nutzbar.

Anschließend wurden alle zwölf vollständigen Verbindungsgruppen nochmals mit
genau diesem neuen zehnjährigen Zertifikat bestanden: inklusive gelieferten
Browsermoduls, Neuladen, echter Ablaufzeit und falschem/richtigem Hostkennwort.
Der abgeglichene Herkunftsendpunkt antwortet für den bestehenden Prüfbetreiber
auch bei Wiederholung mit `approved`. Die neue Verwaltung benötigt lediglich
Anbieternamen und Zugriffsauswahl. Der zuvor beschriebene zusätzliche
Herkunftsfreigabeschritt wurde durch die unten dokumentierte direkte
Zertifikatszulassung ersetzt; kein hier behaupteter grafischer Adminlauf.

## Weitergabeprüfung des aktuellen GitHub-Stands

Servercommit `b7cbbe1b8db0a366a1fac84d647d4385a50d01a3` bestätigt die direkte
Zulassung mit Zertifikatsausstellung. Neue namentlich angelegte Anbieter
brauchen weder Herkunftsregistrierung noch zweiten Freigabeklick. Der genaue
HTTPS-Ursprung bleibt signierter Browserbindungswert; das echte zugelassene
Backend verantwortet seine Webseiten. Die negativen Herkunftstests der
Client-Gegenprüfung betreffen den bewusst fest beschränkten Prüfbetreiber.
Die erste Grantanfrage eines frisch namentlich angelegten Anbieters wurde
zusätzlich vom Server mit echter isolierter Zertifikatskette geprüft.

Client-PR 4 ist nach beiden erfolgreichen GitHub-Prüfläufen übernommen:
Mergecommit `d5a8691a3a6c0c948207e6cc1a42f1dbe1ef0060`. Alle 113 erfassten
Firmwarequellen im Hauptzweig stimmen exakt mit dem geprüften Gerätebau überein.
Am 15. November 2026 wurden beide signierten Pakete mit erfolgreichem
Herausgeber-Commit als 0.2.60/Folge 260 veröffentlicht: `initial-install`
und `application-update`. Beide öffentlichen Katalogwege liefern diese Ausgabe.
Alle fünf Komponenten wurden vollständig zurückgeladen, ihre Signaturen,
Größen, SHA-256, Abbild-/Partitionsstruktur sowie GET/HEAD geprüft. Insgesamt
7488176 Datei-Byte bestätigt; vier Komponenten bytegleich zu 0.2.59, ausschließlich
die Anwendung geändert. Der öffentliche Installer antwortet mit HTTP 200.
Die Anwendung ist bytegleich zum bereits auf dem angeschlossenen C5 geprüften
Stand. Für diesen Veröffentlichungsabschluss wurde kein weiterer Flash-/
Browser-Erstinstallationslauf behauptet.
Ein echter Drittanbieter benötigt seine eigene individuelle Zugangsdatei;
das vorhandene beschränkte Prüfzertifikat wird nicht weitergegeben.

## Geschützte Laufdatei auf dem C5

Mit lokal installierter Firmware 0.2.123 wurde ein vorhandener Archivlauf am echten C5 als `.chost` heruntergeladen und mit einem gültigen Betreiberzertifikat am produktiven Dienst geöffnet. Länge, Originalbytes und SHA-256-Signaturangabe stimmen überein. Der Dienst lehnte die Anfrage ohne Betreiberzertifikat ab. Änderungen und abgeschnittene Blöcke wurden im unabhängigen Firmware-/Importtest abgewiesen.
