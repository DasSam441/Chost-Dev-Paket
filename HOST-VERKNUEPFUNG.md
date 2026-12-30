# HTTPS-Adresse eines C-Hosts über das Nutzerkonto abrufen

**Wie kommt meine externe Seite vom Discord-Login zur HTTPS-Adresse?** Bietet in
eurer Zeitnahme „Mit SilentServer verbinden“ an. Der Nutzer meldet sich dort
zum Beispiel über Discord oder Google mit dem Konto an, unter dem sein C-Host
in [Meine Hosts](https://silentserver.eu/chost/hosts/) erscheint. Euer Backend
kann dann alle zugeordneten Hosts auflisten. Der Nutzer wählt sein Gerät und
der Browser verbindet sich über dessen aktuelles Feld `timingUrl`.

| Was liegt vor? | Was könnt ihr damit tun? |
|---|---|
| Betreiberzertifikat (`.p12`) | Euer Backend weist sich als zugelassener Anbieter aus. |
| Login auf eurer eigenen Seite, auch über Discord | Ihr kennt euren Nutzer und bindet die folgende Anmeldung an seine Sitzung. |
| Bestätigte SilentServer-Anmeldung | Mit dem Zugriffstoken ruft ihr die Hostliste dieses Portal-Kontos ab. |
| `hostId` und `timingUrl` | Ihr erkennt das gewählte Gerät wieder und erreicht es im lokalen Netz. Für Live-Daten folgt die separate [Sitzungsfreigabe](README.md#browserbeispiel). |

Der Betreiberendpunkt bietet **keine Suche nach Discord-ID, Benutzername,
E-Mail-Adresse oder fremder Konto-ID**. Auch bei gleichem Discord-Login auf
beiden Seiten braucht ihr die Rückleitung von SilentServer. Prüft bei einem
fehlenden Gerät zuerst die Zuordnung unter „Meine Hosts“ im gewählten Konto.
Ein neu zugeordnetes Gerät muss sich dort zuerst erfolgreich gemeldet haben.

## Backend-Endpunkt

`POST https://silentserver.eu:47890/chost/api/v1/operators/timing-host` erwartet JSON mit `Content-Type: application/json`. Das Backend verwendet bei jedem Aufruf das gültige C-Host-Betreiberzertifikat für mTLS und prüft das Serverzertifikat für `silentserver.eu`. Betreiberzertifikat, privater Schlüssel, PKCE-Verifier und Zugriffstoken bleiben im Backend. Der Dienst unterstützt kein Browser-CORS.

Alle drei Aktionen (`start`, `exchange`, `list`) gehen an dieselbe Adresse.
In PHP könnt ihr dafür [`chost_operator_json`](backend-example.php) verwenden.
Setzt `certificateFile` und `certificatePassword` in der privaten
Backend-Konfiguration. Der folgende Aufruf erwartet den jeweiligen JSON-Inhalt
als PHP-Array in `$body`.

```php
$reply = chost_operator_json(
    'https://silentserver.eu:47890/chost/api/v1/operators/timing-host',
    $body,
    $configuration
);
```

### 1. Anmeldung starten

Ersetzt die Beispielwerte für jeden Anmeldevorgang. Erzeugt einen zufälligen `state` sowie einen zufälligen PKCE-Verifier im Backend und bindet beide an die laufende Sitzung des Nutzers in der Zeitnahme. `codeChallenge` ist der Base64url-kodierte SHA-256-Hash des Verifiers ohne Füllzeichen. `state` enthält 32 bis 128 Zeichen aus `A–Z a–z 0–9 _ -`. Der Verifier enthält 43 bis 128 Zeichen aus `A–Z a–z 0–9 . _ ~ -`.

```json
{
  "schema": 1,
  "action": "start",
  "redirectUri": "https://zeitnahme.example/silentserver/callback",
  "state": "32-oder-mehr-zufaellige-Zeichen-im-State",
  "codeChallenge": "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"
}
```

`redirectUri` ist die vollständige HTTPS-Adresse eures Backends in kanonischer URL-Form. Sie muss zur Herkunftsfreigabe des Betreiberzertifikats passen und darf weder ein Fragment noch die Query-Parameter `code`, `state` oder `error` enthalten. Die API antwortet mit `schema`, `loginUrl` und `expiresAt` als Unix-Zeit in Sekunden. Leitet den Browser zur `loginUrl` um.

SilentServer verwendet den vorhandenen Portal-Login und zeigt dem Nutzer an, zu welcher Zeitnahme er zurückkehrt. Nach dem Fortfahren leitet SilentServer den Browser an eure Callback-Adresse zurück. Der Redirect enthält einen automatisch übertragenen `code` und den ursprünglichen `state`. Bei der Anmeldung im Portal muss der Nutzer keinen Code eingeben. Die Geräteauswahl erfolgt später in eurer Zeitnahme.

### 2. Callback abschließen

Prüft am Callback, dass `state` exakt zur begonnenen Anmeldung, derselben
Sitzung und demselben Nutzer eurer Seite gehört. Bei `error`, fehlendem `code`,
Kontowechsel oder unpassendem `state` beendet ihr diesen Anmeldevorgang.
Verbraucht den passenden `state` einmal und tauscht den Code im Backend mit
demselben Betreiber und derselben `redirectUri` ein.

```json
{
  "schema": 1,
  "action": "exchange",
  "redirectUri": "https://zeitnahme.example/silentserver/callback",
  "code": "<code aus dem Callback>",
  "codeVerifier": "<ursprünglicher PKCE-Verifier>"
}
```

Bei Erfolg liefert die API `schema`, `accessToken` und `expiresAt`. Der Anmeldestart gilt zehn Minuten. Der Callback-Code ist zwei Minuten lang einmalig einlösbar. Das Zugriffstoken ist eine Stunde gültig und bleibt an den Betreiber und die bestätigte Nutzeranmeldung gebunden. Speichert es nur im Backend in der Sitzung dieses Nutzers. Bei Ablauf kann die Zeitnahme die Anmeldung erneut starten.

### 3. Hostliste abrufen

Verwendet das Token der aktuellen Sitzung. Beim Abmelden oder Kontowechsel
verwerft ihr Token, offene Anmeldevorgänge und angezeigte Adressen. Beendet
auch den Live-Stream. Gebt die Liste nur an die zugehörige Sitzung aus und
verhindert das Zwischenspeichern mit `Cache-Control: no-store`.

```json
{"schema":1,"action":"list","accessToken":"<accessToken aus exchange>"}
```

Beispiel für zwei Geräte im selben Konto. Nur das zweite hat eine bestätigte
HTTPS-Adresse. Die Beispieladresse steht für `2001:db8::1234` und ist für
Dokumentation reserviert. Verwendet zum Testen den echten Wert aus `list`.

```json
{
  "schema": 1,
  "hosts": [
    {
      "hostId": "0123456789abcdef0123456789abcdef",
      "url": "http://192.168.10.5/",
      "timingUrl": null
    },
    {
      "hostId": "fedcba9876543210fedcba9876543210",
      "url": "http://192.168.10.6/",
      "timingUrl": "https://2001-0db8-0000-0000-0000-0000-0000-1234.chosts.silentserver.eu:8443/"
    }
  ]
}
```

`hostId` bleibt bei Adresswechseln stabil. `url` ist die lokale IPv4-Adresse als HTTP-Link oder `null`. `timingUrl` ist der bestätigte HTTPS-DNS-Link auf Port 8443 oder `null`. Ist kein C-Host dem Nutzerkonto zugeordnet, ist `hosts` leer. Entfernte C-Hosts fallen beim nächsten Abruf aus der Liste.

### 4. Das gewählte Gerät im Browser verbinden

Speichert die Auswahl `hostId` pro Nutzer. Holt bei einem erneuten
Verbindungsaufbau eine frische Liste. Sucht darin **genau diese Kennung**,
auch wenn die Reihenfolge wechselt. Fehlt das Gerät, zeigt die Auswahl neu an.
Leitet aus `url`, einer IP-Adresse oder einer Kontokennung keinen HTTPS-Link ab.

Das optionale [Browserbeispiel `timing-address.mjs`](timing-address.mjs)
verwendet `GET /integration/chost/hosts`. **Diese Route stellt ihr auf eurer
eigenen Website bereit.** Sie prüft die Sitzung, führt im Backend `list` aus
und liefert `schema` und `hosts` wie oben. Bei abgelaufener Anmeldung liefert
eure Route `401`. Das Zugriffstoken bleibt im Backend.

```javascript
import {listHosts} from './timing-address.mjs';

const session = new AbortController();
const hosts = await listHosts(session.signal);
if (!hosts.length) throw Error('Bitte das Konto unter „Meine Hosts“ prüfen');
const selectedHostId = await chooseHost(hosts);
```

`chooseHost` ist eure Geräteauswahl. Sie zeigt die Einträge mit `hostId` und
HTTPS-Status an und gibt die ausgewählte Kennung zurück. Beim Abmelden oder
Wechseln des Kontos ruft eure Seite `session.abort()` auf. Erstellt für die
nächste Sitzung einen neuen Controller. Das Modul braucht einen Browser mit
`AbortSignal.any` und `AbortSignal.timeout`.

Fahrt mit dem [Browserbeispiel für `ChostClient`](README.md#browserbeispiel) fort.
Es ruft `await timingAddress(selectedHostId, session.signal)` auf und
übergibt die vollständige Basisadresse an `new ChostClient({host: timingUrl, …})`.
Das Modul ergänzt `/timing/v2/info` selbst. `hostId` dient der Auswahl im Konto.
Die Geräteprüfung über `deviceKeyId` und die Freigabe für `timing.read` und
gegebenenfalls `race.control` bleiben eigene Schritte.

## Wenn die Adresse fehlt oder die Verbindung abbricht

| Beobachtung | Nächster Schritt |
|---|---|
| `hosts: []` oder gewählte Kennung fehlt | Konto und „Meine Hosts“ prüfen. Keine alte Adresse verwenden und kein anderes Gerät automatisch wählen. |
| `timingUrl: null` | Das Gerät ist zugeordnet. Prüft WLAN, globale IPv6 und den HTTPS-Status des Hosts. Erst nach bestätigtem Check-in und betriebsbereitem HTTPS-Anschluss kann die Adresse erscheinen. |
| Adresse vorhanden | Im **Browser am Standort** den [Schnelltest](README.md#schnelltest-über-ipv6-und-https) mit `/timing/v2/info` öffnen. HTTP 200 mit Geräte-JSON bestätigt den Anschluss. `available` für die Live-Zeitnahme prüfen. Auf `/` kann Port 8443 mit HTTP 400 antworten. |
| Adresse vorhanden, Gerät unerreichbar | Liste aktualisieren, DNS und dasselbe IPv6-Netzpräfix (`/64`) prüfen. Die Daten fließen direkt zwischen Browser und ESP. [IPv6 und Browserzugriff](README.md#direkter-https-zugriff-über-ipv6) |

Das Beispiel wiederholt **nur den lesenden Abruf** nach 1, 2, 4 und 8 Sekunden
bei Netzfehlern, Zeitüberschreitung und HTTP 429, 502, 503 oder 504.
Jeder Abruf hat 15 Sekunden Zeit. `timingAddress` wartet so auch auf eine noch fehlende Adresse des gewählten
Geräts. Die erste Auswahl über `listHosts` zeigt dagegen alle Geräte sofort.
Diese Abstände sind Beispiele für eure Seite. `Retry-After` verlängert die
Wartezeit. Bei mehr als 30 Sekunden oder nach dem letzten Versuch übergibt das
Modul die weitere Behandlung an eure Oberfläche. Berücksichtigt dann
`error.retryAfterMs`, bevor ihr „Erneut abrufen“ anbietet.

Gebt dazu vorübergehende Fehler mit ihrem HTTP-Status und gegebenenfalls
`Retry-After` an den Browser weiter. Die PHP-Hilfsfunktion oben fasst
Fehler in einer Ausnahme zusammen. Für diese Unterscheidung muss euer
Backend den Status und den Header der mTLS-Antwort separat auswerten.

Eine verlorene Antwort auf `exchange` kann bedeuten, dass der Einmalcode
bereits eingelöst wurde. Prüft zuerst die eigene Sitzung auf ein gespeichertes
Token. Fehlt es, startet die Anmeldung neu. Für ausstehende Steuerbefehle gilt
die [Wiederaufnahme mit derselben Anfrage](README.md#was-erneut-versuchen-tun-soll).

### Fehler des Betreiberendpunkts

| Ergebnis | Bedeutung |
|---|---|
| TLS-Fehler | Kein akzeptiertes Betreiberzertifikat oder fehlgeschlagene Serverprüfung. |
| HTTP 400 / 415 | Eingabefelder oder Content-Type korrigieren. |
| HTTP 403 | Betreiber, Zertifikat oder Callback-Herkunft gesperrt beziehungsweise nicht zugelassen. |
| HTTP 404 `timing_host_not_found` | Code oder Sitzung ungültig, abgelaufen, bereits eingelöst oder einem anderen Betreiber zugeordnet. |
| HTTP 429 / 503 | Anfrage begrenzen beziehungsweise bei vorübergehender Störung mit Abstand erneut versuchen. |

Für Zeitnahme und Rennleitung am C-Host gilt der bestehende [Timing-v2-Ablauf](README.md).
